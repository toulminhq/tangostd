#define _POSIX_C_SOURCE 200809L
#include "file_internal.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <tangstd/errors.h>

#include "../internal/internal.h"

/* Go default_model.go / require_model.go / is_not_found.go / wrap_not_found.go */

static tangstd_file_model *default_model;

void tangstd_file_init(tangstd_file_model *model) { default_model = model; }

tangstd_file_model *tangstd__file_require_model(tangine_error **err) {
    if (default_model == NULL) {
        *err = tangine_errorf("file: model not configured (call file.Init first)");
        return NULL;
    }
    *err = NULL;
    return default_model;
}

tangine_error *tangstd__file_path_err(const char *op, const char *path, int err_no) {
    tangstd__file_path_error *e = calloc(1, sizeof *e);
    if (!e) return tangine_errorf("out of memory");
    e->base.type = TANGSTD__FILE_PATH_ERROR_TYPE;
    e->base.message = tangstd__sprintf("%s %s: %s", op, path,
                                        err_no == EXDEV ? "path escapes from parent" : strerror(err_no));
    e->err_no = err_no;
    if (!e->base.message) {
        free(e);
        return tangine_errorf("out of memory");
    }
    return &e->base;
}

/* Go는 S3 NoSuchKey·404 응답도 없음으로 본다. 이 포트에는 S3 백엔드가 없어 로컬 ENOENT만 본다. */
bool tangstd__file_is_not_found(tangine_error *err) {
    for (tangine_error *e = err; e; e = e->cause)
        if (e->type && strcmp(e->type, TANGSTD__FILE_PATH_ERROR_TYPE) == 0 &&
            ((tangstd__file_path_error *)e)->err_no == ENOENT)
            return true;
    return false;
}

tangine_error *tangstd__file_wrap_not_found(tangine_error *err) {
    if (!tangstd__file_is_not_found(err)) return err;
    tangstd_service_error *se = tangstd_errors_wrap(404, "not_found", "file not found", err);
    return se ? &se->base : tangine_errorf("out of memory");
}
