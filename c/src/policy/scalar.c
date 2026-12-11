#define _POSIX_C_SOURCE 200809L
#include "policy_internal.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

bool tangostd__policy_is_nil_value(const toulmin_value *v) {
    if (toulmin_value_is_nil(v)) return true;
    return toulmin_value_kind_of(v) == TOULMIN_VALUE_PTR && toulmin_value_ptr_data(v) == NULL;
}

bool tangostd__policy_scalar_form(const toulmin_value *v, char **out, size_t *out_len) {
    *out = NULL;
    *out_len = 0;
    tangostd__buf b = {0};
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_STRING: {
        size_t n = 0;
        const char *s = toulmin_value_as_string(v, &n);
        tangostd__buf_putn(&b, s, n);
        break;
    }
    case TOULMIN_VALUE_INT:
        tangostd__buf_printf(&b, "%" PRId64, toulmin_value_as_int(v));
        break;
    case TOULMIN_VALUE_FLOAT:
        tangostd__fmt_float(&b, toulmin_value_as_float(v), 'f');
        break;
    default:
        return false;
    }
    *out_len = b.len;
    *out = tangostd__buf_take(&b);
    return *out != NULL;
}

toulmin_error *tangostd__policy_scalar_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                           const char *name, char **out, size_t *out_len) {
    *out = NULL;
    *out_len = 0;
    toulmin_value *v = NULL;
    if (!toulmin_specs_get(ctx, specs, n, name, &v)) return toulmin_errorf("policy: missing input \"%s\"", name);
    toulmin_error *e = NULL;
    if (toulmin_value_is_nil(v)) {
        *out = strdup("");
        if (!*out) e = toulmin_errorf("out of memory");
    } else if (!tangostd__policy_scalar_form(v, out, out_len)) {
        e = toulmin_errorf("policy: input \"%s\": want string or number, got %s", name, toulmin_value_type_name(v));
    }
    toulmin_value_release(v);
    return e;
}
