#include "price_internal.h"

#include <math.h>
#include <string.h>

toulmin_error *tangostd_price_calculate_discount(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud) {
    (void)ud;
    double base;
    toulmin_error *err = tangostd__price_num_arg(ctx, specs, n, "base-price", &base);
    if (err) return err;
    if (base < 0) return toulmin_errorf("negative base price");
    toulmin_value *v = NULL;
    bool empty = toulmin_specs_get(ctx, specs, n, "discount", &v) && toulmin_value_kind_of(v) == TOULMIN_VALUE_NIL;
    toulmin_value_release(v);
    if (empty) return toulmin_specs_set(ctx, specs, n, "item", toulmin_value_nil());
    const tangostd_price_discount_spec *d;
    err = tangostd__price_discount_arg(ctx, specs, n, &d);
    if (!err) err = tangostd_price_discount_spec_validate(d);
    if (err) return err;
    double amount = tangostd__price_calc_discount(base, d);
    if (!isfinite(amount)) return toulmin_errorf("non-finite discount");
    toulmin_value *item = toulmin_value_map();
    if (!item || toulmin_value_map_set(item, "amount", toulmin_value_float(amount)) ||
        toulmin_value_map_set(item, "discount", tangostd__price_discount_evidence(d))) {
        toulmin_value_release(item);
        return toulmin_errorf("discount allocation failed");
    }
    return toulmin_specs_set(ctx, specs, n, "item", item);
}

toulmin_error *tangostd_price_sum_discounts(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud) {
    (void)ud;
    toulmin_value *items = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n, "items", TOULMIN_VALUE_LIST, &items);
    if (err) return err;
    toulmin_value *applied = toulmin_value_list();
    if (!applied) err = toulmin_errorf("discount allocation failed");
    double total = 0;
    for (size_t i = 0; !err && i < toulmin_value_len(items); i++) {
        toulmin_value *row = toulmin_value_list_at(items, i), *d = NULL, *a = NULL;
        if (toulmin_value_kind_of(row) == TOULMIN_VALUE_NIL) continue;
        if (!toulmin_value_map_get(row, "discount", &d) || !toulmin_value_ptr_type(d) ||
            strcmp(toulmin_value_ptr_type(d), TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE) || !toulmin_value_ptr_data(d) ||
            !toulmin_value_map_get(row, "amount", &a) || toulmin_value_kind_of(a) != TOULMIN_VALUE_FLOAT ||
            toulmin_value_as_float(a) < 0 || !isfinite(total + toulmin_value_as_float(a))) {
            err = toulmin_errorf("invalid discount item %zu", i);
            break;
        }
        total += toulmin_value_as_float(a);
        if (toulmin_value_list_append(applied, toulmin_value_retain(d))) err = toulmin_errorf("discount allocation failed");
    }
    toulmin_value_release(items);
    if (err) {
        toulmin_value_release(applied);
        return err;
    }
    err = toulmin_specs_set(ctx, specs, n, "applied", applied);
    if (err) return err;
    return toulmin_specs_set(ctx, specs, n, "total", toulmin_value_float(total));
}

toulmin_error *tangostd_price_cap_discount(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, void *ud) {
    (void)ud;
    double base, total, cap;
    toulmin_error *err = tangostd__price_num_arg(ctx, specs, n, "base-price", &base);
    if (!err) err = tangostd__price_num_arg(ctx, specs, n, "total", &total);
    if (!err) err = tangostd__price_num_arg(ctx, specs, n, "cap", &cap);
    if (err) return err;
    if (base < 0 || total < 0) return toulmin_errorf("negative price or total");
    if (cap > 0 && cap < total) total = cap;
    if (base < total) total = base;
    err = toulmin_specs_set(ctx, specs, n, "discount", toulmin_value_float(total));
    if (err) return err;
    return toulmin_specs_set(ctx, specs, n, "final", toulmin_value_float(base - total));
}
