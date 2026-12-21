#define _POSIX_C_SOURCE 200809L
#include "feature_internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* argNum, hashPercentage, sameAttr */

tangine_error *tangstd__feature_arg_num(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                         const char *name, double *out) {
    *out = 0;
    tangine_value *v = NULL;
    if (!tangine_specs_get(ctx, specs, n, name, &v)) return tangine_errorf("feature: missing input \"%s\"", name);
    double x;
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_FLOAT: x = tangine_value_as_float(v); break;
    case TANGINE_VALUE_INT: x = (double)tangine_value_as_int(v); break;
    default: {
        tangine_error *e = tangine_errorf("feature: input \"%s\": want a number, got %s", name,
                                          tangine_value_type_name(v));
        tangine_value_release(v);
        return e;
    }
    }
    tangine_value_release(v);
    if (isnan(x) || isinf(x)) {
        tangstd__buf b = {0};
        tangstd__fmt_float(&b, x, 'g');
        char *s = tangstd__buf_take(&b);
        tangine_error *e = tangine_errorf("feature: input \"%s\": %s is not a finite number", name, s ? s : "");
        free(s);
        return e;
    }
    *out = x;
    return NULL;
}

double tangstd__feature_hash_percentage(const char *user_id) {
    uint32_t h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)(user_id ? user_id : ""); *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return (double)h / 4294967296.0;
}

bool tangstd__feature_same_attr(const tangine_value *a, const tangine_value *b) {
    bool an = tangine_value_is_nil(a), bn = tangine_value_is_nil(b);
    if (an || bn) return an && bn;
    tangine_value_kind k = tangine_value_kind_of(a);
    if (k != tangine_value_kind_of(b)) return false;
    size_t la, lb;
    switch (k) {
    case TANGINE_VALUE_BOOL: return tangine_value_as_bool(a) == tangine_value_as_bool(b);
    case TANGINE_VALUE_INT: return tangine_value_as_int(a) == tangine_value_as_int(b);
    case TANGINE_VALUE_FLOAT: return tangine_value_as_float(a) == tangine_value_as_float(b);
    case TANGINE_VALUE_STRING: {
        const char *sa = tangine_value_as_string(a, &la), *sb = tangine_value_as_string(b, &lb);
        return la == lb && memcmp(sa, sb, la) == 0;
    }
    case TANGINE_VALUE_TIME: return tangine_value_as_time(a) == tangine_value_as_time(b);
    case TANGINE_VALUE_ERROR: return tangine_value_as_error(a) == tangine_value_as_error(b);
    case TANGINE_VALUE_PTR: {
        const char *ta = tangine_value_ptr_type(a), *tb = tangine_value_ptr_type(b);
        return ta && tb && strcmp(ta, tb) == 0 && tangine_value_ptr_data(a) == tangine_value_ptr_data(b);
    }
    default: /* BYTES, LIST, MAP, REF: Go에서 비교할 수 없는 형 */
        return false;
    }
}
