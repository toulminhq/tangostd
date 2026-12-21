#define _POSIX_C_SOURCE 200809L
#include "policy_internal.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

bool tangstd__policy_is_nil_value(const tangine_value *v) {
    if (tangine_value_is_nil(v)) return true;
    return tangine_value_kind_of(v) == TANGINE_VALUE_PTR && tangine_value_ptr_data(v) == NULL;
}

bool tangstd__policy_scalar_form(const tangine_value *v, char **out, size_t *out_len) {
    *out = NULL;
    *out_len = 0;
    tangstd__buf b = {0};
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_STRING: {
        size_t n = 0;
        const char *s = tangine_value_as_string(v, &n);
        tangstd__buf_putn(&b, s, n);
        break;
    }
    case TANGINE_VALUE_INT:
        tangstd__buf_printf(&b, "%" PRId64, tangine_value_as_int(v));
        break;
    case TANGINE_VALUE_FLOAT:
        tangstd__fmt_float(&b, tangine_value_as_float(v), 'f');
        break;
    default:
        return false;
    }
    *out_len = b.len;
    *out = tangstd__buf_take(&b);
    return *out != NULL;
}

tangine_error *tangstd__policy_scalar_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                           const char *name, char **out, size_t *out_len) {
    *out = NULL;
    *out_len = 0;
    tangine_value *v = NULL;
    if (!tangine_specs_get(ctx, specs, n, name, &v)) return tangine_errorf("policy: missing input \"%s\"", name);
    tangine_error *e = NULL;
    if (tangine_value_is_nil(v)) {
        *out = strdup("");
        if (!*out) e = tangine_errorf("out of memory");
    } else if (!tangstd__policy_scalar_form(v, out, out_len)) {
        e = tangine_errorf("policy: input \"%s\": want string or number, got %s", name, tangine_value_type_name(v));
    }
    tangine_value_release(v);
    return e;
}
