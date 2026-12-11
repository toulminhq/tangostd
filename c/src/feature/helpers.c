#define _POSIX_C_SOURCE 200809L
#include "feature_internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* argNum, hashPercentage, sameAttr */

toulmin_error *tangostd__feature_arg_num(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                         const char *name, double *out) {
    *out = 0;
    toulmin_value *v = NULL;
    if (!toulmin_specs_get(ctx, specs, n, name, &v)) return toulmin_errorf("feature: missing input \"%s\"", name);
    double x;
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_FLOAT: x = toulmin_value_as_float(v); break;
    case TOULMIN_VALUE_INT: x = (double)toulmin_value_as_int(v); break;
    default: {
        toulmin_error *e = toulmin_errorf("feature: input \"%s\": want a number, got %s", name,
                                          toulmin_value_type_name(v));
        toulmin_value_release(v);
        return e;
    }
    }
    toulmin_value_release(v);
    if (isnan(x) || isinf(x)) {
        tangostd__buf b = {0};
        tangostd__fmt_float(&b, x, 'g');
        char *s = tangostd__buf_take(&b);
        toulmin_error *e = toulmin_errorf("feature: input \"%s\": %s is not a finite number", name, s ? s : "");
        free(s);
        return e;
    }
    *out = x;
    return NULL;
}

double tangostd__feature_hash_percentage(const char *user_id) {
    uint32_t h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)(user_id ? user_id : ""); *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return (double)h / 4294967296.0;
}

bool tangostd__feature_same_attr(const toulmin_value *a, const toulmin_value *b) {
    bool an = toulmin_value_is_nil(a), bn = toulmin_value_is_nil(b);
    if (an || bn) return an && bn;
    toulmin_value_kind k = toulmin_value_kind_of(a);
    if (k != toulmin_value_kind_of(b)) return false;
    size_t la, lb;
    switch (k) {
    case TOULMIN_VALUE_BOOL: return toulmin_value_as_bool(a) == toulmin_value_as_bool(b);
    case TOULMIN_VALUE_INT: return toulmin_value_as_int(a) == toulmin_value_as_int(b);
    case TOULMIN_VALUE_FLOAT: return toulmin_value_as_float(a) == toulmin_value_as_float(b);
    case TOULMIN_VALUE_STRING: {
        const char *sa = toulmin_value_as_string(a, &la), *sb = toulmin_value_as_string(b, &lb);
        return la == lb && memcmp(sa, sb, la) == 0;
    }
    case TOULMIN_VALUE_TIME: return toulmin_value_as_time(a) == toulmin_value_as_time(b);
    case TOULMIN_VALUE_ERROR: return toulmin_value_as_error(a) == toulmin_value_as_error(b);
    case TOULMIN_VALUE_PTR: {
        const char *ta = toulmin_value_ptr_type(a), *tb = toulmin_value_ptr_type(b);
        return ta && tb && strcmp(ta, tb) == 0 && toulmin_value_ptr_data(a) == toulmin_value_ptr_data(b);
    }
    default: /* BYTES, LIST, MAP, REF: Go에서 비교할 수 없는 형 */
        return false;
    }
}
