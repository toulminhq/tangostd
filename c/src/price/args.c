#define _POSIX_C_SOURCE 200809L
#include "price_internal.h"

#include <math.h>

#include "../internal/internal.h"

toulmin_error *tangostd__price_num_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                       const char *name, double *out) {
    *out = 0;
    toulmin_value *v = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n, name, TOULMIN_VALUE_ANY, &v);
    if (err) return err;
    double x;
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_FLOAT: x = toulmin_value_as_float(v); break;
    case TOULMIN_VALUE_INT:   x = (double)toulmin_value_as_int(v); break;
    default:
        err = toulmin_errorf("price: input \"%s\": want a number, got %s", name, toulmin_value_type_name(v));
        toulmin_value_release(v);
        return err;
    }
    toulmin_value_release(v);
    if (isnan(x) || isinf(x))
        return toulmin_errorf("price: input \"%s\": %s is not a finite number", name,
                              isnan(x) ? "NaN" : (x > 0 ? "+Inf" : "-Inf"));
    *out = x;
    return NULL;
}

toulmin_error *tangostd__price_discount_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                            const tangostd_price_discount_spec **out) {
    *out = tangostd__price_find_discount_spec(specs, n);
    if (*out) return NULL;
    toulmin_value *v = NULL;
    toulmin_error *err = tangostd__arg_ptr(ctx, specs, n, "discount", TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE, &v);
    if (err) return err;
    /* 값은 spec·Context가 쥐고 있으므로 구조체는 차용한다 */
    *out = toulmin_value_ptr_data(v);
    toulmin_value_release(v);
    if (!*out) return toulmin_errorf("price: input \"%s\" is nil", "discount");
    return NULL;
}

double tangostd__price_calc_discount(double base_price, const tangostd_price_discount_spec *db) {
    double d = base_price * db->rate + db->fixed;
    if (db->min > 0 && d < db->min) d = db->min;
    if (db->max > 0 && d > db->max) d = db->max;
    return d;
}
