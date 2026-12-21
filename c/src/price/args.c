#define _POSIX_C_SOURCE 200809L
#include "price_internal.h"

#include <math.h>

#include "../internal/internal.h"

tangine_error *tangstd__price_num_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                       const char *name, double *out) {
    *out = 0;
    tangine_value *v = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n, name, TANGINE_VALUE_ANY, &v);
    if (err) return err;
    double x;
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_FLOAT: x = tangine_value_as_float(v); break;
    case TANGINE_VALUE_INT:   x = (double)tangine_value_as_int(v); break;
    default:
        err = tangine_errorf("price: input \"%s\": want a number, got %s", name, tangine_value_type_name(v));
        tangine_value_release(v);
        return err;
    }
    tangine_value_release(v);
    if (isnan(x) || isinf(x))
        return tangine_errorf("price: input \"%s\": %s is not a finite number", name,
                              isnan(x) ? "NaN" : (x > 0 ? "+Inf" : "-Inf"));
    *out = x;
    return NULL;
}

tangine_error *tangstd__price_discount_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                            const tangstd_price_discount_spec **out) {
    *out = tangstd__price_find_discount_spec(specs, n);
    if (*out) return NULL;
    tangine_value *v = NULL;
    tangine_error *err = tangstd__arg_ptr(ctx, specs, n, "discount", TANGSTD_PRICE_DISCOUNT_SPEC_TYPE, &v);
    if (err) return err;
    /* 값은 spec·Context가 쥐고 있으므로 구조체는 차용한다 */
    *out = tangine_value_ptr_data(v);
    tangine_value_release(v);
    if (!*out) return tangine_errorf("price: input \"%s\" is nil", "discount");
    return NULL;
}

double tangstd__price_calc_discount(double base_price, const tangstd_price_discount_spec *db) {
    double d = base_price * db->rate + db->fixed;
    if (db->min > 0 && d < db->min) d = db->min;
    if (db->max > 0 && d > db->max) d = db->max;
    return d;
}
