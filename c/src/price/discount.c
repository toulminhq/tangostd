#include "price_internal.h"

#include <math.h>
#include <string.h>

tangine_error *tangstd_price_calculate_discount(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud) {
    (void)ud;
    double base;
    tangine_error *err = tangstd__price_num_arg(ctx, specs, n, "base-price", &base);
    if (err) return err;
    if (base < 0) return tangine_errorf("negative base price");
    tangine_value *v = NULL;
    bool empty = tangine_specs_get(ctx, specs, n, "discount", &v) && tangine_value_kind_of(v) == TANGINE_VALUE_NIL;
    tangine_value_release(v);
    if (empty) return tangine_specs_set(ctx, specs, n, "item", tangine_value_nil());
    const tangstd_price_discount_spec *d;
    err = tangstd__price_discount_arg(ctx, specs, n, &d);
    if (!err) err = tangstd_price_discount_spec_validate(d);
    if (err) return err;
    double amount = tangstd__price_calc_discount(base, d);
    if (!isfinite(amount)) return tangine_errorf("non-finite discount");
    tangine_value *item = tangine_value_map();
    if (!item || tangine_value_map_set(item, "amount", tangine_value_float(amount)) ||
        tangine_value_map_set(item, "discount", tangstd__price_discount_evidence(d))) {
        tangine_value_release(item);
        return tangine_errorf("discount allocation failed");
    }
    return tangine_specs_set(ctx, specs, n, "item", item);
}

tangine_error *tangstd_price_sum_discounts(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud) {
    (void)ud;
    tangine_value *items = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n, "items", TANGINE_VALUE_LIST, &items);
    if (err) return err;
    tangine_value *applied = tangine_value_list();
    if (!applied) err = tangine_errorf("discount allocation failed");
    double total = 0;
    for (size_t i = 0; !err && i < tangine_value_len(items); i++) {
        tangine_value *row = tangine_value_list_at(items, i), *d = NULL, *a = NULL;
        if (tangine_value_kind_of(row) == TANGINE_VALUE_NIL) continue;
        if (!tangine_value_map_get(row, "discount", &d) || !tangine_value_ptr_type(d) ||
            strcmp(tangine_value_ptr_type(d), TANGSTD_PRICE_DISCOUNT_SPEC_TYPE) || !tangine_value_ptr_data(d) ||
            !tangine_value_map_get(row, "amount", &a) || tangine_value_kind_of(a) != TANGINE_VALUE_FLOAT ||
            tangine_value_as_float(a) < 0 || !isfinite(total + tangine_value_as_float(a))) {
            err = tangine_errorf("invalid discount item %zu", i);
            break;
        }
        total += tangine_value_as_float(a);
        if (tangine_value_list_append(applied, tangine_value_retain(d))) err = tangine_errorf("discount allocation failed");
    }
    tangine_value_release(items);
    if (err) {
        tangine_value_release(applied);
        return err;
    }
    err = tangine_specs_set(ctx, specs, n, "applied", applied);
    if (err) return err;
    return tangine_specs_set(ctx, specs, n, "total", tangine_value_float(total));
}

tangine_error *tangstd_price_cap_discount(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud) {
    (void)ud;
    double base, total, cap;
    tangine_error *err = tangstd__price_num_arg(ctx, specs, n, "base-price", &base);
    if (!err) err = tangstd__price_num_arg(ctx, specs, n, "total", &total);
    if (!err) err = tangstd__price_num_arg(ctx, specs, n, "cap", &cap);
    if (err) return err;
    if (base < 0 || total < 0) return tangine_errorf("negative price or total");
    if (cap > 0 && cap < total) total = cap;
    if (base < total) total = base;
    err = tangine_specs_set(ctx, specs, n, "discount", tangine_value_float(total));
    if (err) return err;
    return tangine_specs_set(ctx, specs, n, "final", tangine_value_float(base - total));
}
