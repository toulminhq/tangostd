#define _POSIX_C_SOURCE 200809L
#include <tangostd/file.h>
#include <tangostd/errors.h>

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../../src/file/file_internal.h"
#include "test.h"

/* t.TempDir() 대신 build/ 아래 mkdtemp(시험 뒤에 지우지 않는다) */
static char *temp_dir(void) {
    char cwd[4096];
    if (!getcwd(cwd, sizeof cwd)) return NULL;
    size_t n = strlen(cwd) + 64;
    char *t = malloc(n);
    snprintf(t, n, "%s/build/file_test_XXXXXX", cwd);
    if (!mkdtemp(t)) {
        free(t);
        return NULL;
    }
    return t;
}

static char *join(const char *a, const char *b) {
    size_t n = strlen(a) + strlen(b) + 2;
    char *s = malloc(n);
    snprintf(s, n, "%s/%s", a, b);
    return s;
}

static bool write_file(const char *path, const char *data) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    fputs(data, f);
    return fclose(f) == 0;
}

/* 내용(호출자 free) 또는 NULL */
static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    char buf[4096];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = '\0';
    return strdup(buf);
}

static bool not_exist(const char *path) {
    struct stat st;
    return stat(path, &st) != 0 && errno == ENOENT;
}

static toulmin_spec *in_str(const char *name, const char *v) { return toulmin_in_spec_value(name, toulmin_value_string(v)); }

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}

static void destroy(tangostd_file_model *m) { m->destroy(m->self); }

static bool is_status(toulmin_error *err, int status) {
    tangostd_service_error *se = tangostd_errors_as_service_error(err);
    return se && se->status == status;
}

static toulmin_error *upload(tangostd_file_model *f, const char *key, const char *body) {
    return f->upload(f->self, NULL, key, body, strlen(body));
}

static toulmin_error *download(tangostd_file_model *f, const char *key, char **out) {
    size_t n;
    *out = NULL;
    return f->download(f->self, NULL, key, out, &n);
}

/* 오류를 확인하고 놓는다 */
static bool take_err(toulmin_error *err) {
    bool had = err != NULL;
    toulmin_error_free(err);
    return had;
}

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_file_funcs, "src/file");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestInit / TestRequireModel */
static void test_init_require_model(void) {
    tangostd_file_init(NULL);
    toulmin_error *e = NULL;
    ASSERT_NULL(tangostd__file_require_model(&e));
    ASSERT_TRUE(take_err(e));
    char *root = temp_dir();
    tangostd_file_model *m = tangostd_file_new_local_file(root);
    tangostd_file_init(m);
    ASSERT_PTR_EQ(tangostd__file_require_model(&e), m);
    ASSERT_NULL(e);
    tangostd_file_init(NULL);
    destroy(m);
    free(root);
}

/* TestNewLocalFile */
static void test_new_local_file(void) {
    tangostd_file_model *m = tangostd_file_new_local_file("/srv/up");
    tangostd__file_local *f = m->self;
    ASSERT_STR_EQ(f->root, "/srv/up");
    destroy(m);
}

/* TestDelete */
static void test_delete(void) {
    char *root = temp_dir();
    char *path = join(root, "a.txt");
    ASSERT_TRUE(write_file(path, "x"));
    tangostd_file_model *m = tangostd_file_new_local_file(root);
    tangostd_file_init(m);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *key = in_str("key", "a.txt");
    ASSERT_FALSE(take_err(tangostd_file_delete(ctx, &key, 1, NULL)));
    ASSERT_TRUE(not_exist(path));
    ASSERT_TRUE(take_err(tangostd_file_delete(ctx, NULL, 0, NULL)));
    ASSERT_FALSE(take_err(tangostd_file_delete(ctx, &key, 1, NULL)));
    tangostd_file_init(NULL);
    ASSERT_TRUE(take_err(tangostd_file_delete(ctx, &key, 1, NULL)));
    toulmin_spec_free(key);
    toulmin_map_context_destroy(ctx);
    destroy(m);
    free(path);
    free(root);
}

/* TestDownload (로컬 부분) */
static void test_download(void) {
    char *root = temp_dir();
    char *path = join(root, "a.txt");
    ASSERT_TRUE(write_file(path, "hello"));
    tangostd_file_model *m = tangostd_file_new_local_file(root);
    tangostd_file_init(m);
    toulmin_context *ctx = new_ctx();
    const char *content[] = {"content"};
    toulmin_spec *key = in_str("key", "a.txt");
    toulmin_spec *out = toulmin_out_spec("body", content, 1);
    toulmin_spec *s[2] = {key, out};
    ASSERT_FALSE(take_err(tangostd_file_download(ctx, s, 2, NULL)));
    toulmin_value *v = ctx->get(ctx, "content");
    ASSERT_STR_EQ(v ? toulmin_value_as_string(v, NULL) : NULL, "hello");
    ASSERT_TRUE(take_err(tangostd_file_download(ctx, NULL, 0, NULL)));
    toulmin_spec *missing = in_str("key", "missing.txt");
    toulmin_error *err = tangostd_file_download(ctx, &missing, 1, NULL);
    ASSERT_TRUE(is_status(err, 404));
    toulmin_error_free(err);
    toulmin_spec *bad_out = toulmin_out_spec("body", NULL, 0);
    toulmin_spec *s2[2] = {key, bad_out};
    ASSERT_TRUE(take_err(tangostd_file_download(ctx, s2, 2, NULL)));
    tangostd_file_init(NULL);
    ASSERT_TRUE(take_err(tangostd_file_download(ctx, &key, 1, NULL)));
    toulmin_spec_free(key);
    toulmin_spec_free(out);
    toulmin_spec_free(missing);
    toulmin_spec_free(bad_out);
    toulmin_map_context_destroy(ctx);
    destroy(m);
    free(path);
    free(root);
}

/* TestIsNotFound / TestWrapNotFound (로컬 부분: fs.ErrNotExist를 감싼 오류, 다른 오류) */
static void test_is_not_found_wrap_not_found(void) {
    toulmin_error *nf = toulmin_error_wrap(tangostd__file_path_err("open", "x", ENOENT), "x");
    ASSERT_TRUE(tangostd__file_is_not_found(nf));
    toulmin_error *got = tangostd__file_wrap_not_found(nf);
    tangostd_service_error *se = tangostd_errors_as_service_error(got);
    ASSERT_TRUE(se && se->status == 404 && strcmp(se->code, "not_found") == 0);
    ASSERT_TRUE(toulmin_error_is(got, nf));
    toulmin_error_free(got);

    ASSERT_FALSE(tangostd__file_is_not_found(NULL));
    toulmin_error *other = toulmin_errorf("other");
    ASSERT_FALSE(tangostd__file_is_not_found(other));
    ASSERT_PTR_EQ(tangostd__file_wrap_not_found(other), other);
    toulmin_error_free(other);
    toulmin_error *denied = tangostd__file_path_err("open", "x", EACCES);
    ASSERT_FALSE(tangostd__file_is_not_found(denied));
    ASSERT_PTR_EQ(tangostd__file_wrap_not_found(denied), denied);
    toulmin_error_free(denied);
}

/* TestLocalFileDelete */
static void test_local_file_delete(void) {
    char *root = temp_dir();
    char *path = join(root, "a.txt");
    ASSERT_TRUE(write_file(path, "x"));
    tangostd_file_model *f = tangostd_file_new_local_file(root);
    ASSERT_FALSE(take_err(f->del(f->self, NULL, "a.txt")));
    ASSERT_TRUE(not_exist(path));
    ASSERT_FALSE(take_err(f->del(f->self, NULL, "a.txt")));
    char *dir = join(root, "dir");
    ASSERT_TRUE(mkdir(dir, 0755) == 0);
    char *b = join(dir, "b");
    ASSERT_TRUE(write_file(b, "x"));
    ASSERT_TRUE(take_err(f->del(f->self, NULL, "dir")));
    destroy(f);
    free(b);
    free(dir);
    free(path);
    free(root);
}

/* TestLocalFileDownload */
static void test_local_file_download(void) {
    char *root = temp_dir();
    char *path = join(root, "a.txt");
    ASSERT_TRUE(write_file(path, "hello"));
    tangostd_file_model *f = tangostd_file_new_local_file(root);
    char *got;
    ASSERT_FALSE(take_err(download(f, "a.txt", &got)));
    ASSERT_STR_EQ(got, "hello");
    free(got);
    ASSERT_TRUE(take_err(download(f, "missing.txt", &got)));
    ASSERT_TRUE(take_err(download(f, "../a.txt", &got)));
    ASSERT_NULL(got);
    destroy(f);
    free(path);
    free(root);
}

/* TestLocalFileEscape */
static void test_local_file_escape(void) {
    char *base = temp_dir();
    char *root = join(base, "root");
    char *outside = join(base, "secret.txt");
    ASSERT_TRUE(write_file(outside, "secret"));
    tangostd_file_model *f = tangostd_file_new_local_file(root);
    const char *keys[] = {"../secret.txt", "a/../../secret.txt", outside, ""};
    for (size_t i = 0; i < 4; i++) {
        toulmin_error *err = upload(f, keys[i], "pwned");
        ASSERT_TRUE(is_status(err, 400));
        toulmin_error_free(err);
        char *got;
        err = download(f, keys[i], &got);
        ASSERT_TRUE(is_status(err, 400));
        toulmin_error_free(err);
        err = f->del(f->self, NULL, keys[i]);
        ASSERT_TRUE(is_status(err, 400));
        toulmin_error_free(err);
    }
    char *s = read_file(outside);
    ASSERT_STR_EQ(s, "secret");
    free(s);
    ASSERT_FALSE(take_err(upload(f, "in/a.txt", "ok")));
    char *link = join(root, "link");
    ASSERT_TRUE(symlink(base, link) == 0);
    char *got = NULL;
    ASSERT_TRUE(take_err(download(f, "link/secret.txt", &got)));
    free(got);
    ASSERT_TRUE(take_err(f->del(f->self, NULL, "link/secret.txt")));
    ASSERT_TRUE(take_err(upload(f, "link/secret.txt", "pwned")));
    s = read_file(outside);
    ASSERT_STR_EQ(s, "secret");
    free(s);
    ASSERT_FALSE(take_err(download(f, "in/a.txt", &got)));
    free(got);
    destroy(f);
    free(link);
    free(outside);
    free(root);
    free(base);
}

/* TestLocalFileRoot */
static void test_local_file_root(void) {
    char *base = temp_dir();
    char *missing = join(base, "missing");
    tangostd_file_model *f = tangostd_file_new_local_file(missing);
    char *got = NULL;
    toulmin_error *err = download(f, "a.txt", &got);
    ASSERT_TRUE(tangostd__file_is_not_found(err));
    toulmin_error_free(err);
    ASSERT_FALSE(take_err(f->del(f->self, NULL, "a.txt")));
    ASSERT_FALSE(take_err(upload(f, "a.txt", "x")));
    destroy(f);
    char *file = join(base, "file");
    ASSERT_TRUE(write_file(file, ""));
    char *under = join(file, "root");
    f = tangostd_file_new_local_file(under);
    ASSERT_TRUE(take_err(upload(f, "a.txt", "x")));
    destroy(f);
    f = tangostd_file_new_local_file(file);
    ASSERT_TRUE(take_err(upload(f, "a.txt", "x")));
    destroy(f);
    free(under);
    free(file);
    free(missing);
    free(base);
}

/* TestLocalFileUpload (iotest.ErrReader 경우는 바이트 배열 API라 없다) */
static void test_local_file_upload(void) {
    char *root = temp_dir();
    tangostd_file_model *f = tangostd_file_new_local_file(root);
    ASSERT_FALSE(take_err(upload(f, "a/b/c.txt", "nested")));
    char *path = join(root, "a/b/c.txt");
    char *s = read_file(path);
    ASSERT_STR_EQ(s, "nested");
    free(s);
    ASSERT_TRUE(take_err(upload(f, "a/b/c.txt/d.txt", "x")));
    ASSERT_TRUE(take_err(upload(f, "a/b", "x")));
    ASSERT_TRUE(take_err(upload(f, "../e.txt", "x")));
    destroy(f);
    free(path);
    free(root);
}

/* TestOpenLocalRoot */
static void test_open_local_root(void) {
    char *dir = temp_dir();
    int fd;
    char *name;
    toulmin_error *err = tangostd__file_open_local_root(dir, "../x", false, &fd, &name);
    ASSERT_TRUE(is_status(err, 400));
    toulmin_error_free(err);
    char *blocker = join(dir, "file");
    ASSERT_TRUE(write_file(blocker, "x"));
    char *under = join(blocker, "root");
    err = tangostd__file_open_local_root(under, "a.txt", true, &fd, &name);
    ASSERT_TRUE(err != NULL && fd == -1);
    toulmin_error_free(err);
    char *missing = join(dir, "missing");
    err = tangostd__file_open_local_root(missing, "a.txt", false, &fd, &name);
    ASSERT_TRUE(tangostd__file_is_not_found(err));
    toulmin_error_free(err);
    char *created = join(dir, "new");
    err = tangostd__file_open_local_root(created, "a/b.txt", true, &fd, &name);
    ASSERT_NULL(err);
    ASSERT_STR_EQ(name, "a/b.txt");
    struct stat st;
    ASSERT_TRUE(stat(created, &st) == 0 && S_ISDIR(st.st_mode));
    if (fd >= 0) close(fd);
    free(name);
    free(created);
    free(missing);
    free(under);
    free(blocker);
    free(dir);
}

/* TestUpload */
static void test_upload(void) {
    char *root = temp_dir();
    tangostd_file_model *m = tangostd_file_new_local_file(root);
    tangostd_file_init(m);
    toulmin_context *ctx = new_ctx();
    toulmin_spec *key = in_str("key", "a/b.txt"), *body = in_str("body", "hello");
    const char *stored[] = {"stored"};
    toulmin_spec *out = toulmin_out_spec("key", stored, 1);
    toulmin_spec *s[3] = {key, body, out};
    ASSERT_FALSE(take_err(tangostd_file_upload(ctx, s, 3, NULL)));
    char *path = join(root, "a/b.txt");
    char *got = read_file(path);
    ASSERT_STR_EQ(got, "hello");
    free(got);
    toulmin_value *v = ctx->get(ctx, "stored");
    ASSERT_STR_EQ(v ? toulmin_value_as_string(v, NULL) : NULL, "a/b.txt");
    ASSERT_TRUE(take_err(tangostd_file_upload(ctx, &body, 1, NULL)));
    ASSERT_TRUE(take_err(tangostd_file_upload(ctx, &key, 1, NULL)));
    toulmin_spec *bad_out = toulmin_out_spec("key", NULL, 0);
    toulmin_spec *s2[3] = {key, body, bad_out};
    ASSERT_TRUE(take_err(tangostd_file_upload(ctx, s2, 3, NULL)));
    toulmin_spec *deep = in_str("key", "a/b.txt/c");
    toulmin_spec *s3[2] = {deep, body};
    ASSERT_TRUE(take_err(tangostd_file_upload(ctx, s3, 2, NULL)));
    tangostd_file_init(NULL);
    ASSERT_TRUE(take_err(tangostd_file_upload(ctx, s, 2, NULL)));
    toulmin_spec_free(key);
    toulmin_spec_free(body);
    toulmin_spec_free(out);
    toulmin_spec_free(bad_out);
    toulmin_spec_free(deep);
    toulmin_map_context_destroy(ctx);
    destroy(m);
    free(path);
    free(root);
}

void run_tests(void) {
    test_funcs();
    test_init_require_model();
    test_new_local_file();
    test_delete();
    test_download();
    test_is_not_found_wrap_not_found();
    test_local_file_delete();
    test_local_file_download();
    test_local_file_escape();
    test_local_file_root();
    test_local_file_upload();
    test_open_local_root();
    test_upload();
}
