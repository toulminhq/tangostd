#define _POSIX_C_SOURCE 200809L
#include "file_internal.h"

#include <stdlib.h>

#include "../internal/internal.h"

/* Go upload.go / download.go / delete.go — do 함수 */

toulmin_error *tangostd_file_upload(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    toulmin_value *body = NULL;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "key", &key);
    if (!err) err = toulmin_arg(ctx, specs, n_specs, "body", TOULMIN_VALUE_STRING, &body);
    tangostd_file_model *model = NULL;
    if (!err) model = tangostd__file_require_model(&err);
    if (!err) {
        size_t n = 0;
        const char *p = toulmin_value_as_string(body, &n);
        err = model->upload(model->self, ctx, key, p, n);
    }
    if (!err) {
        toulmin_value *v = toulmin_value_string(key);
        err = v ? toulmin_specs_set(ctx, specs, n_specs, "key", v) : toulmin_errorf("out of memory");
    }
    toulmin_value_release(body);
    free(key);
    return err;
}

toulmin_error *tangostd_file_download(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) return err;
    tangostd_file_model *model = tangostd__file_require_model(&err);
    char *data = NULL;
    size_t n = 0;
    if (!err) {
        err = model->download(model->self, ctx, key, &data, &n);
        if (err) err = tangostd__file_wrap_not_found(err);
    }
    free(key);
    if (err) return err;
    toulmin_value *v = toulmin_value_string_n(data, n);
    free(data);
    return v ? toulmin_specs_set(ctx, specs, n_specs, "body", v) : toulmin_errorf("out of memory");
}

toulmin_error *tangostd_file_delete(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) return err;
    tangostd_file_model *model = tangostd__file_require_model(&err);
    if (!err) err = model->del(model->self, ctx, key);
    free(key);
    return err;
}
