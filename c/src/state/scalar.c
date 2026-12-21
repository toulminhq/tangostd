#define _POSIX_C_SOURCE 200809L
#include "state_internal.h"
#include "../internal/internal.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

/* scalarForm: 문자열 형은 그대로, 정수 형은 10진, 실수 형은 지수 없는 10진. nil·그 밖은 false. */
bool tangstd__state_scalar_form(const tangine_value *v, char **out) {
    *out = NULL;
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_STRING: {
        size_t n;
        const char *s = tangine_value_as_string(v, &n);
        char *c = malloc(n + 1);
        if (!c) return false;
        memcpy(c, s, n);
        c[n] = '\0';
        *out = c;
        return true;
    }
    case TANGINE_VALUE_INT:
        *out = tangstd__sprintf("%" PRId64, tangine_value_as_int(v));
        return *out != NULL;
    case TANGINE_VALUE_FLOAT: {
        tangstd__buf b = {0};
        tangstd__fmt_float(&b, tangine_value_as_float(v), 'f');
        *out = tangstd__buf_take(&b);
        return *out != NULL;
    }
    default:
        return false;
    }
}

/* scalarArg: 필수 입력 name을 비교 형태로 읽는다(nil은 ""). */
tangine_error *tangstd__state_scalar_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          const char *name, char **out) {
    *out = NULL;
    tangine_value *v = NULL;
    if (!tangine_specs_get(ctx, specs, n_specs, name, &v))
        return tangine_errorf("state: missing input \"%s\"", name);
    if (tangine_value_is_nil(v)) {
        tangine_value_release(v);
        *out = malloc(1);
        if (!*out) return tangine_errorf("state: out of memory");
        (*out)[0] = '\0';
        return NULL;
    }
    if (!tangstd__state_scalar_form(v, out)) {
        tangine_error *e = tangine_errorf("state: input \"%s\": want string or number, got %s", name,
                                          tangine_value_type_name(v));
        tangine_value_release(v);
        return e;
    }
    tangine_value_release(v);
    return NULL;
}
