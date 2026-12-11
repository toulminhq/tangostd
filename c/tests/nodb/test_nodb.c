#define _GNU_SOURCE /* glibc regex의 \s \w \b */
#include <dirent.h>
#include <regex.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "test.h"

/* Go 루트 시험 TestNoDBImport / TestNoDBContract 대응.
   패키지 = src/<이름>/(.c·.h) + include/tangostd/<이름>.h. 패키지가 끌어오는 것은 #include 줄이다.
   in-repo 의존: <tangostd/X.h> 또는 "../X/…" 꼴 include → 패키지 X. */

/* isDBImport: C SQL DB 클라이언트 헤더(libpq, SQLite, MySQL/MariaDB, ODBC) */
static bool is_db_include(const char *path) {
    static const char *exact[] = {"libpq-fe.h", "sqlite3.h", "mysql.h", "sql.h", "sqlext.h", NULL};
    static const char *prefix[] = {"libpq/", "postgresql/", "mysql/", "mariadb/", NULL};
    for (int i = 0; exact[i]; i++)
        if (strcmp(path, exact[i]) == 0) return true;
    for (int i = 0; prefix[i]; i++)
        if (strncmp(path, prefix[i], strlen(prefix[i])) == 0) return true;
    return false;
}

#define MAXP 64
#define MAXI 256
typedef struct pkg { char name[256]; char *imps[MAXI]; size_t n; } pkg;
static pkg pkgs[MAXP];
static size_t npkgs;

static pkg *find_pkg(const char *name) {
    for (size_t i = 0; i < npkgs; i++)
        if (strcmp(pkgs[i].name, name) == 0) return &pkgs[i];
    return NULL;
}

static void add_imp(pkg *p, const char *imp) {
    for (size_t i = 0; i < p->n; i++)
        if (strcmp(p->imps[i], imp) == 0) return;
    if (p->n < MAXI) p->imps[p->n++] = strdup(imp);
}

/* 파일의 #include를 p의 import로 모은다. in-repo는 "pkg:<이름>"으로 적는다. */
static void scan_file(pkg *p, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[1024];
    while (fgets(line, sizeof line, f)) {
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (*s != '#') continue;
        s++;
        while (*s == ' ' || *s == '\t') s++;
        if (strncmp(s, "include", 7) != 0) continue;
        s += 7;
        while (*s == ' ' || *s == '\t') s++;
        char close = *s == '<' ? '>' : *s == '"' ? '"' : 0;
        if (!close) continue;
        char *e = strchr(s + 1, close);
        if (!e) continue;
        *e = '\0';
        const char *inc = s + 1;
        char buf[300];
        if (strncmp(inc, "tangostd/", 9) == 0) {
            snprintf(buf, sizeof buf, "pkg:%.*s", (int)(strcspn(inc + 9, ".")), inc + 9);
            add_imp(p, buf);
        } else if (strncmp(inc, "../", 3) == 0 && strchr(inc + 3, '/')) {
            snprintf(buf, sizeof buf, "pkg:%.*s", (int)(strchr(inc + 3, '/') - (inc + 3)), inc + 3);
            add_imp(p, buf);
        } else add_imp(p, inc);
    }
    fclose(f);
}

static bool ends_with(const char *s, const char *suf) {
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

/* repoImports: src/ 아래 패키지 폴더마다 시험이 아닌 .c·.h와 공개 헤더의 include */
static void repo_imports(void) {
    DIR *d = opendir("src");
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) && npkgs < MAXP) {
        if (de->d_name[0] == '.') continue;
        char dir[512];
        snprintf(dir, sizeof dir, "src/%s", de->d_name);
        struct stat st;
        if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
        pkg *p = &pkgs[npkgs++];
        snprintf(p->name, sizeof p->name, "%s", de->d_name);
        DIR *d2 = opendir(dir);
        struct dirent *f;
        while (d2 && (f = readdir(d2))) {
            if (strncmp(f->d_name, "test_", 5) == 0) continue;
            if (!ends_with(f->d_name, ".c") && !ends_with(f->d_name, ".h")) continue;
            char path[1024];
            snprintf(path, sizeof path, "%s/%s", dir, f->d_name);
            scan_file(p, path);
        }
        if (d2) closedir(d2);
        char hdr[512];
        snprintf(hdr, sizeof hdr, "include/tangostd/%s.h", de->d_name);
        scan_file(p, hdr);
    }
    closedir(d);
}

/* dbImportChain: 처음 닿는 DB 헤더까지의 사슬을 out에 " → "로 잇는다. 없으면 false. */
static bool db_import_chain(pkg *p, bool *seen, char *out, size_t outn) {
    size_t idx = (size_t)(p - pkgs);
    if (seen[idx]) return false;
    seen[idx] = true;
    for (size_t i = 0; i < p->n; i++) {
        const char *imp = p->imps[i];
        if (is_db_include(imp)) {
            snprintf(out, outn, "%s → %s", p->name, imp);
            return true;
        }
        if (strncmp(imp, "pkg:", 4) != 0) continue;
        pkg *q = find_pkg(imp + 4);
        if (!q) continue;
        char sub[2048];
        if (db_import_chain(q, seen, sub, sizeof sub)) {
            snprintf(out, outn, "%s → %s", p->name, sub);
            return true;
        }
    }
    return false;
}

static void test_no_db_import(void) {
    struct { const char *p; bool want; } cases[] = {
        {"libpq-fe.h", true}, {"libpq/libpq-fs.h", true}, {"postgresql/libpq-fe.h", true}, {"sqlite3.h", true},
        {"mysql.h", true},    {"mysql/mysql.h", true},    {"sql.h", true},                 {"sqlext.h", true},
        {"sqlite3ext_x.h", false}, {"libpqx.h", false},   {"stdio.h", false},              {"openssl/evp.h", false},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        if (is_db_include(cases[i].p) != cases[i].want) {
            tangostd_test_failures++;
            fprintf(stderr, "FAIL is_db_include(%s) != %d\n", cases[i].p, cases[i].want);
        }
        tangostd_test_checks++;
    }
    repo_imports();
    if (npkgs < 20) fprintf(stderr, "found only %zu packages; the walk is broken\n", npkgs);
    ASSERT_TRUE(npkgs >= 20);
    for (size_t i = 0; i < npkgs; i++) {
        bool seen[MAXP] = {0};
        char chain[4096];
        bool bad = db_import_chain(&pkgs[i], seen, chain, sizeof chain);
        if (bad) fprintf(stderr, "DB access import: %s\n", chain);
        ASSERT_FALSE(bad);
    }
    for (size_t i = 0; i < npkgs; i++)
        for (size_t j = 0; j < pkgs[i].n; j++) free(pkgs[i].imps[j]);
}

/* dbContractChecks (Go 정규식의 glibc ERE판: (?m)·Go 기본 '.'은 REG_NEWLINE, (?i)는 REG_ICASE,
   느긋한 .+?는 일치 여부만 보므로 .+로 같다) */
static const struct { const char *re; int icase; const char *reason; } checks[] = {
    {"^\\s*-?\\s*query:", 0, "SQL 포트(ports[].query)"},
    {"^\\s*canonical_(ddl|queries):", 0, "canonical_ddl / canonical_queries"},
    {"\\b(create|alter|drop)\\s+(table|index)\\b", 1, "DDL 문"},
    {"\\binsert\\s+into\\b|\\bdelete\\s+from\\b|\\bupdate\\s+\\w+\\s+set\\b|\\bselect\\b.+\\bfrom\\b", 1, "SQL 쿼리 문"},
    {"postgres", 1, "postgres 구현 계약"},
};

/* dbContractReasons: 맞은 검사의 사유를 ", "로 이어 out에. 맞은 개수를 돌려준다. */
static int db_contract_reasons(const char *content, char *out, size_t outn) {
    int n = 0;
    out[0] = '\0';
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        regex_t re;
        if (regcomp(&re, checks[i].re, REG_EXTENDED | REG_NOSUB | REG_NEWLINE | (checks[i].icase ? REG_ICASE : 0)) != 0) {
            fprintf(stderr, "bad regex %s\n", checks[i].re);
            continue;
        }
        if (regexec(&re, content, 0, NULL, 0) == 0) {
            size_t l = strlen(out);
            snprintf(out + l, outn - l, "%s%s", n ? ", " : "", checks[i].reason);
            n++;
        }
        regfree(&re);
    }
    return n;
}

static char *read_all(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *s = malloc((size_t)n + 1);
    if (s && fread(s, 1, (size_t)n, f) != (size_t)n) { free(s); s = NULL; }
    if (s) s[n] = '\0';
    fclose(f);
    return s;
}

static size_t nfiles;

static void walk_yaml(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.') continue;
        if (strcmp(dir, ".") == 0 && strcmp(de->d_name, "build") == 0) continue;
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) { walk_yaml(path); continue; }
        if (strcmp(de->d_name, "interface.yaml") != 0) continue;
        nfiles++;
        char *data = read_all(path);
        ASSERT_NOT_NULL(data);
        if (!data) continue;
        char reasons[512];
        int n = db_contract_reasons(data, reasons, sizeof reasons);
        if (n) fprintf(stderr, "%s: DB contract: %s\n", path, reasons);
        ASSERT_TRUE(n == 0);
        free(data);
    }
    closedir(d);
}

static void test_no_db_contract(void) {
    const char *violating =
        "ports:\n  - name: X\n    when: manifest.cache.backend == \"postgres\"\n    query:\n      cardinality: one\n"
        "canonical_ddl: |\n  CREATE TABLE t (k TEXT);\ncanonical_queries: |\n  SELECT v FROM t WHERE k = @k;\n";
    char reasons[512];
    int n = db_contract_reasons(violating, reasons, sizeof reasons);
    if (n != 5) fprintf(stderr, "detector must flag all five signs, got %s\n", reasons);
    ASSERT_TRUE(n == 5);
    ASSERT_TRUE(db_contract_reasons("version: 1\npackage: p\ndescription: \"DB-free\"\nports: []\n", reasons, sizeof reasons) == 0);
    walk_yaml(".");
    if (nfiles == 0) fprintf(stderr, "no interface.yaml found; the walk is broken\n");
    ASSERT_TRUE(nfiles > 0);
}

void run_tests(void) {
    test_no_db_import();
    test_no_db_contract();
}
