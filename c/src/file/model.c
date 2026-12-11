#define _POSIX_C_SOURCE 200809L
#include "file_internal.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <tangostd/errors.h>

#include "../internal/internal.h"

/* Go default_model.go / require_model.go / is_not_found.go / wrap_not_found.go */

static tangostd_file_model *default_model;

void tangostd_file_init(tangostd_file_model *model) { default_model = model; }

tangostd_file_model *tangostd__file_require_model(toulmin_error **err) {
    if (default_model == NULL) {
        *err = toulmin_errorf("file: model not configured (call file.Init first)");
        return NULL;
    }
    *err = NULL;
    return default_model;
}

toulmin_error *tangostd__file_path_err(const char *op, const char *path, int err_no) {
    tangostd__file_path_error *e = calloc(1, sizeof *e);
    if (!e) return toulmin_errorf("out of memory");
    e->base.type = TANGOSTD__FILE_PATH_ERROR_TYPE;
    e->base.message = tangostd__sprintf("%s %s: %s", op, path,
                                        err_no == EXDEV ? "path escapes from parent" : strerror(err_no));
    e->err_no = err_no;
    if (!e->base.message) {
        free(e);
        return toulmin_errorf("out of memory");
    }
    return &e->base;
}

/* Go는 S3 NoSuchKey·404 응답도 없음으로 본다. 이 포트에는 S3 백엔드가 없어 로컬 ENOENT만 본다. */
bool tangostd__file_is_not_found(toulmin_error *err) {
    for (toulmin_error *e = err; e; e = e->cause)
        if (e->type && strcmp(e->type, TANGOSTD__FILE_PATH_ERROR_TYPE) == 0 &&
            ((tangostd__file_path_error *)e)->err_no == ENOENT)
            return true;
    return false;
}

toulmin_error *tangostd__file_wrap_not_found(toulmin_error *err) {
    if (!tangostd__file_is_not_found(err)) return err;
    tangostd_service_error *se = tangostd_errors_wrap(404, "not_found", "file not found", err);
    return se ? &se->base : toulmin_errorf("out of memory");
}
