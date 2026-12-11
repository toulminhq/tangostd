#define _POSIX_C_SOURCE 200809L
#include "session_internal.h"

#include <stdlib.h>
#include <tangostd/errors.h>

#include "../internal/internal.h"

/* Go set.go / get.go / delete.go — do 함수 */

toulmin_error *tangostd_session_set(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL, *value = NULL;
    int64_t ttl = 0;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "key", &key);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "value", &value);
    if (!err) err = tangostd__arg_int(ctx, specs, n_specs, "ttl", &ttl);
    tangostd_session_model *model = NULL;
    if (!err) model = tangostd__session_require_model(&err);
    if (!err) {
        toulmin_value *v = toulmin_value_string(value);
        if (!v) err = toulmin_errorf("out of memory");
        else {
            err = model->set(model->self, ctx, key, v, (int64_t)((uint64_t)ttl * 1000000000ULL));
            toulmin_value_release(v);
        }
    }
    free(key);
    free(value);
    return err;
}

/* json.Unmarshal(…, &string)이 문자열이 아닌 JSON 값에 내는 오류 */
static toulmin_error *unmarshal_type_error(const toulmin_value *v) {
    const char *kind = "number";
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_MAP: kind = "object"; break;
    case TOULMIN_VALUE_LIST: kind = "array"; break;
    case TOULMIN_VALUE_BOOL: kind = "bool"; break;
    default: break;
    }
    return toulmin_errorf("json: cannot unmarshal %s into Go value of type string", kind);
}

toulmin_error *tangostd_session_get(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) return err;
    tangostd_session_model *model = tangostd__session_require_model(&err);
    if (err) {
        free(key);
        return err;
    }
    bool found = false;
    toulmin_value *v = NULL;
    err = model->get(model->self, ctx, key, &found, &v);
    free(key);
    if (err) {
        toulmin_value_release(v);
        return err;
    }
    if (!found) {
        tangostd_service_error *se = tangostd_errors_new(404, "not_found", "session not found");
        return se ? &se->base : toulmin_errorf("out of memory");
    }
    /* null은 Go에서 string을 바꾸지 않는다(빈 문자열로 남는다) */
    if (toulmin_value_is_nil(v)) {
        toulmin_value_release(v);
        v = toulmin_value_string("");
    } else if (toulmin_value_kind_of(v) != TOULMIN_VALUE_STRING) {
        err = unmarshal_type_error(v);
        toulmin_value_release(v);
        return err;
    }
    if (!v) return toulmin_errorf("out of memory");
    return toulmin_specs_set(ctx, specs, n_specs, "value", v);
}

toulmin_error *tangostd_session_delete(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *key = NULL;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "key", &key);
    if (err) return err;
    tangostd_session_model *model = tangostd__session_require_model(&err);
    if (!err) err = model->del(model->self, ctx, key);
    free(key);
    return err;
}
