#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE /* syscall() */
#include "file_internal.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/openat2.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <tangostd/errors.h>

#include "../internal/internal.h"

/* Go local_file*.go / new_local_file.go / open_local_root.go.
   Go os.Root 대응: 루트 디렉터리 fd를 열고 그 아래 경로는 openat2(RESOLVE_BENEATH)로만 푼다.
   그래서 루트 안 심볼릭 링크로 루트 밖에 닿으면 EXDEV("path escapes from parent")다. */

/* 경로를 '/'로 나눠 "", "."는 버리고 ".."는 앞 성분을 지운 정리된 경로(Go filepath.Clean)를 만든다.
   루트 위로 올라가면(앞 성분이 없는 "..") false — Go filepath.IsLocal의 거부 조건이다.
   빈 문자열·절대 경로도 false. 성공 시 *out은 정리된 경로("."일 수 있다, 호출자 free). */
static bool clean_local(const char *key, char **out) {
    if (key[0] == '\0' || key[0] == '/') return false;
    size_t n = strlen(key);
    char *buf = malloc(n + 2);
    if (!buf) return false;
    size_t len = 0;
    const char *p = key;
    while (*p) {
        const char *e = strchr(p, '/');
        size_t cl = e ? (size_t)(e - p) : strlen(p);
        if (cl == 0 || (cl == 1 && p[0] == '.')) {
            /* 건너뜀 */
        } else if (cl == 2 && p[0] == '.' && p[1] == '.') {
            if (len == 0) {
                free(buf);
                return false;
            }
            while (len > 0 && buf[len - 1] != '/') len--;
            if (len > 0) len--; /* 구분자 */
        } else {
            if (len > 0) buf[len++] = '/';
            memcpy(buf + len, p, cl);
            len += cl;
        }
        p += cl;
        if (*p == '/') p++;
    }
    if (len == 0) buf[len++] = '.';
    buf[len] = '\0';
    *out = buf;
    return true;
}

static int beneath_open(int dirfd, const char *path, int flags, mode_t mode) {
    struct open_how how;
    memset(&how, 0, sizeof how);
    how.flags = (unsigned long long)(flags | O_CLOEXEC);
    how.mode = (flags & O_CREAT) ? mode : 0;
    how.resolve = RESOLVE_BENEATH | RESOLVE_NO_MAGICLINKS;
    return (int)syscall(SYS_openat2, dirfd, path, &how, sizeof how);
}

/* os.MkdirAll(path, 0o755) — 루트 디렉터리용(루트 밖 경로이므로 일반 mkdir) */
static toulmin_error *mkdir_all(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) return NULL;
        return tangostd__file_path_err("mkdir", path, ENOTDIR);
    }
    char *p = strdup(path);
    if (!p) return toulmin_errorf("out of memory");
    for (char *s = p + 1; *s; s++) {
        if (*s != '/') continue;
        *s = '\0';
        if (mkdir(p, 0755) != 0 && errno != EEXIST) {
            toulmin_error *e = tangostd__file_path_err("mkdir", p, errno);
            free(p);
            return e;
        }
        *s = '/';
    }
    if (mkdir(p, 0755) != 0) {
        int en = errno;
        if (!(en == EEXIST && stat(p, &st) == 0 && S_ISDIR(st.st_mode))) {
            toulmin_error *e = tangostd__file_path_err("mkdir", p, en == EEXIST ? ENOTDIR : en);
            free(p);
            return e;
        }
    }
    free(p);
    return NULL;
}

toulmin_error *tangostd__file_open_local_root(const char *root, const char *key, bool create, int *root_fd, char **name) {
    *root_fd = -1;
    *name = NULL;
    char *clean = NULL;
    if (!clean_local(key, &clean)) {
        tangostd_service_error *se = tangostd_errors_new(400, "bad_request", "invalid file key");
        return se ? &se->base : toulmin_errorf("out of memory");
    }
    if (create) {
        toulmin_error *e = mkdir_all(root);
        if (e) {
            free(clean);
            return e;
        }
    }
    int fd = open(root, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) {
        int en = errno;
        free(clean);
        return tangostd__file_path_err("open", root, en);
    }
    *root_fd = fd;
    *name = clean;
    return NULL;
}

/* Root.MkdirAll(dir, 0o755): 앞에서부터 성분마다 루트 아래로 열어 보고, 없으면 부모 안에 만든다. */
static toulmin_error *mkdir_all_beneath(int root_fd, const char *dir) {
    if (strcmp(dir, ".") == 0) return NULL;
    char *p = strdup(dir);
    if (!p) return toulmin_errorf("out of memory");
    size_t n = strlen(p);
    for (size_t i = 0; i <= n; i++) {
        if (p[i] != '/' && p[i] != '\0') continue;
        char saved = p[i];
        p[i] = '\0';
        int fd = beneath_open(root_fd, p, O_RDONLY | O_DIRECTORY, 0);
        if (fd < 0 && errno == ENOENT) {
            char *slash = strrchr(p, '/');
            int pfd = root_fd;
            const char *base = p;
            if (slash) {
                *slash = '\0';
                pfd = beneath_open(root_fd, p, O_RDONLY | O_DIRECTORY, 0);
                *slash = '/';
                base = slash + 1;
            }
            if (pfd >= 0) {
                int rc = mkdirat(pfd, base, 0755);
                int en = errno;
                if (pfd != root_fd) close(pfd);
                if (rc != 0 && en != EEXIST) {
                    toulmin_error *e = tangostd__file_path_err("mkdirat", p, en);
                    free(p);
                    return e;
                }
                fd = beneath_open(root_fd, p, O_RDONLY | O_DIRECTORY, 0);
            }
        }
        if (fd < 0) {
            toulmin_error *e = tangostd__file_path_err("mkdirat", p, errno);
            free(p);
            return e;
        }
        close(fd);
        p[i] = saved;
    }
    free(p);
    return NULL;
}

/* filepath.Dir(정리된 이름) */
static char *dir_of(const char *name) {
    const char *s = strrchr(name, '/');
    if (!s) return strdup(".");
    return strndup(name, (size_t)(s - name));
}

static toulmin_error *lf_upload(void *self, toulmin_context *ctx, const char *key, const void *body, size_t n) {
    (void)ctx;
    tangostd__file_local *f = self;
    int rfd;
    char *name;
    toulmin_error *err = tangostd__file_open_local_root(f->root, key, true, &rfd, &name);
    if (err) return err;
    char *dir = dir_of(name);
    if (!dir) err = toulmin_errorf("out of memory");
    else err = mkdir_all_beneath(rfd, dir);
    free(dir);
    if (!err) {
        int fd = beneath_open(rfd, name, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) err = tangostd__file_path_err("openat", name, errno);
        else {
            const char *p = body;
            while (n > 0) {
                ssize_t w = write(fd, p, n);
                if (w < 0) {
                    if (errno == EINTR) continue;
                    err = tangostd__file_path_err("write", name, errno);
                    break;
                }
                p += w;
                n -= (size_t)w;
            }
            if (close(fd) != 0 && !err) err = tangostd__file_path_err("close", name, errno);
        }
    }
    free(name);
    close(rfd);
    return err;
}

static toulmin_error *lf_download(void *self, toulmin_context *ctx, const char *key, char **out, size_t *out_n) {
    (void)ctx;
    tangostd__file_local *f = self;
    int rfd;
    char *name;
    toulmin_error *err = tangostd__file_open_local_root(f->root, key, false, &rfd, &name);
    if (err) return err;
    int fd = beneath_open(rfd, name, O_RDONLY, 0);
    if (fd < 0) err = tangostd__file_path_err("openat", name, errno);
    else {
        tangostd__buf b = {0};
        char chunk[8192];
        for (;;) {
            ssize_t r = read(fd, chunk, sizeof chunk);
            if (r < 0) {
                if (errno == EINTR) continue;
                err = tangostd__file_path_err("read", name, errno);
                break;
            }
            if (r == 0) break;
            tangostd__buf_putn(&b, chunk, (size_t)r);
        }
        close(fd);
        if (err) tangostd__buf_free(&b);
        else {
            size_t len = b.len;
            char *data = tangostd__buf_take(&b);
            if (!data) err = toulmin_errorf("out of memory");
            else {
                *out = data;
                *out_n = len;
            }
        }
    }
    free(name);
    close(rfd);
    return err;
}

/* Root.Remove: 파일 또는 빈 디렉터리를 지운다. 없는 파일(또는 루트)은 오류가 아니다. */
static toulmin_error *lf_del(void *self, toulmin_context *ctx, const char *key) {
    (void)ctx;
    tangostd__file_local *f = self;
    int rfd;
    char *name;
    toulmin_error *err = tangostd__file_open_local_root(f->root, key, false, &rfd, &name);
    if (!err) {
        const char *slash = strrchr(name, '/');
        const char *base = slash ? slash + 1 : name;
        int pfd = rfd;
        if (strcmp(base, ".") == 0) err = tangostd__file_path_err("remove", name, EINVAL);
        else if (slash) {
            char *parent = strndup(name, (size_t)(slash - name));
            if (!parent) err = toulmin_errorf("out of memory");
            else {
                pfd = beneath_open(rfd, parent, O_RDONLY | O_DIRECTORY, 0);
                if (pfd < 0) err = tangostd__file_path_err("remove", name, errno);
                free(parent);
            }
        }
        if (!err) {
            if (unlinkat(pfd, base, 0) != 0) {
                int en = errno;
                if (en == EISDIR && unlinkat(pfd, base, AT_REMOVEDIR) == 0) en = 0;
                else if (en == EISDIR) en = errno;
                if (en) err = tangostd__file_path_err("remove", name, en);
            }
        }
        if (pfd >= 0 && pfd != rfd) close(pfd);
        free(name);
        close(rfd);
    }
    if (tangostd__file_is_not_found(err)) {
        toulmin_error_free(err);
        return NULL;
    }
    return err;
}

static void lf_destroy(void *self) {
    tangostd__file_local *f = self;
    if (!f) return;
    free(f->root);
    free(f);
}

tangostd_file_model *tangostd_file_new_local_file(const char *root) {
    tangostd__file_local *f = calloc(1, sizeof *f);
    if (!f) return NULL;
    f->root = strdup(root ? root : "");
    if (!f->root) {
        free(f);
        return NULL;
    }
    f->model.upload = lf_upload;
    f->model.download = lf_download;
    f->model.del = lf_del;
    f->model.destroy = lf_destroy;
    f->model.self = f;
    return &f->model;
}
