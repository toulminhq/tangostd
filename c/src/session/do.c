#define _POSIX_C_SOURCE 200809L
#include "session_internal.h"

#include <stdlib.h>

#include "../internal/internal.h"

/* Go set.go / get.go / delete.go — do 함수 */

tangine_error *tangstd_session_set(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL, *value = NULL;
    int64_t ttl = 0;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "key", &key);
    if (!err) err = tangstd__arg_string(ctx, specs, n_specs, "value", &value);
    if (!err) err = tangstd__arg_int(ctx, specs, n_specs, "ttl", &ttl);
    tangstd_session_model *model = NULL;
    if (!err) model = tangstd__session_require_model(&err);
    if (!err) {
        tangine_value *v = tangine_value_string(value);
        if (!v) err = tangine_errorf("out of memory");
        else {
            err = model->set(model->self, ctx, key, v, (int64_t)((uint64_t)ttl * 1000000000ULL));
            tangine_value_release(v);
        }
    }
    free(key);
    free(value);
    return err;
}

/* json.Unmarshal(…, &string)이 문자열이 아닌 JSON 값에 내는 오류 */
static tangine_error *unmarshal_type_error(const tangine_value *v) {
    const char *kind = "number";
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_MAP: kind = "object"; break;
    case TANGINE_VALUE_LIST: kind = "array"; break;
    case TANGINE_VALUE_BOOL: kind = "bool"; break;
    default: break;
    }
    return tangine_errorf("json: cannot unmarshal %s into Go value of type string", kind);
}

tangine_error *tangstd_session_get(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) return err;
    tangstd_session_model *model = tangstd__session_require_model(&err);
    if (err) {
        free(key);
        return err;
    }
    bool found = false;
    tangine_value *v = NULL;
    err = model->get(model->self, ctx, key, &found, &v);
    free(key);
    if (err) {
        tangine_value_release(v);
        return err;
    }
    /* null은 Go에서 string을 바꾸지 않는다(빈 문자열로 남는다) */
    if (!found || tangine_value_is_nil(v)) {
        tangine_value_release(v);
        v = tangine_value_string("");
    } else if (tangine_value_kind_of(v) != TANGINE_VALUE_STRING) {
        err = unmarshal_type_error(v);
        tangine_value_release(v);
        return err;
    }
    if (!v) return tangine_errorf("out of memory");
    err = tangine_specs_set(ctx, specs, n_specs, "found", tangine_value_bool(found));
    if (err) {
        tangine_value_release(v);
        return err;
    }
    return tangine_specs_set(ctx, specs, n_specs, "value", v);
}

tangine_error *tangstd_session_delete(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) return err;
    tangstd_session_model *model = tangstd__session_require_model(&err);
    if (!err) err = model->del(model->self, ctx, key);
    free(key);
    return err;
}
