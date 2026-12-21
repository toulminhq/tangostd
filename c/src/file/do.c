#define _POSIX_C_SOURCE 200809L
#include "file_internal.h"

#include <stdlib.h>

#include "../internal/internal.h"

/* Go upload.go / download.go / delete.go — do 함수 */

tangine_error *tangstd_file_upload(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    tangine_value *body = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "key", &key);
    if (!err) err = tangine_arg(ctx, specs, n_specs, "body", TANGINE_VALUE_STRING, &body);
    tangstd_file_model *model = NULL;
    if (!err) model = tangstd__file_require_model(&err);
    if (!err) {
        size_t n = 0;
        const char *p = tangine_value_as_string(body, &n);
        err = model->upload(model->self, ctx, key, p, n);
    }
    if (!err) {
        tangine_value *v = tangine_value_string(key);
        err = v ? tangine_specs_set(ctx, specs, n_specs, "key", v) : tangine_errorf("out of memory");
    }
    tangine_value_release(body);
    free(key);
    return err;
}

tangine_error *tangstd_file_download(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) return err;
    tangstd_file_model *model = tangstd__file_require_model(&err);
    char *data = NULL;
    size_t n = 0;
    if (!err) {
        err = model->download(model->self, ctx, key, &data, &n);
        if (err) err = tangstd__file_wrap_not_found(err);
    }
    free(key);
    if (err) return err;
    tangine_value *v = tangine_value_string_n(data, n);
    free(data);
    return v ? tangine_specs_set(ctx, specs, n_specs, "body", v) : tangine_errorf("out of memory");
}

tangine_error *tangstd_file_delete(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) return err;
    tangstd_file_model *model = tangstd__file_require_model(&err);
    if (!err) err = model->del(model->self, ctx, key);
    free(key);
    return err;
}
