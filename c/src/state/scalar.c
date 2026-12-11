#define _POSIX_C_SOURCE 200809L
#include "state_internal.h"
#include "../internal/internal.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

/* scalarForm: 문자열 형은 그대로, 정수 형은 10진, 실수 형은 지수 없는 10진. nil·그 밖은 false. */
bool tangostd__state_scalar_form(const toulmin_value *v, char **out) {
    *out = NULL;
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_STRING: {
        size_t n;
        const char *s = toulmin_value_as_string(v, &n);
        char *c = malloc(n + 1);
        if (!c) return false;
        memcpy(c, s, n);
        c[n] = '\0';
        *out = c;
        return true;
    }
    case TOULMIN_VALUE_INT:
        *out = tangostd__sprintf("%" PRId64, toulmin_value_as_int(v));
        return *out != NULL;
    case TOULMIN_VALUE_FLOAT: {
        tangostd__buf b = {0};
        tangostd__fmt_float(&b, toulmin_value_as_float(v), 'f');
        *out = tangostd__buf_take(&b);
        return *out != NULL;
    }
    default:
        return false;
    }
}

/* scalarArg: 필수 입력 name을 비교 형태로 읽는다(nil은 ""). */
toulmin_error *tangostd__state_scalar_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          const char *name, char **out) {
    *out = NULL;
    toulmin_value *v = NULL;
    if (!toulmin_specs_get(ctx, specs, n_specs, name, &v))
        return toulmin_errorf("state: missing input \"%s\"", name);
    if (toulmin_value_is_nil(v)) {
        toulmin_value_release(v);
        *out = malloc(1);
        if (!*out) return toulmin_errorf("state: out of memory");
        (*out)[0] = '\0';
        return NULL;
    }
    if (!tangostd__state_scalar_form(v, out)) {
        toulmin_error *e = toulmin_errorf("state: input \"%s\": want string or number, got %s", name,
                                          toulmin_value_type_name(v));
        toulmin_value_release(v);
        return e;
    }
    toulmin_value_release(v);
    return NULL;
}
