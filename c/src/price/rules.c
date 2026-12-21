#define _POSIX_C_SOURCE 200809L
#include "price_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* 판정과 근거를 내고 TANGINE_OK를 돌려준다. */
static tangine_status verdict(double *out_verdict, void **out_evidence, double v, tangine_value *ev) {
    *out_verdict = v;
    *out_evidence = ev;
    return TANGINE_OK;
}

/* 입력 오류: -1, 근거는 오류 값 */
static tangine_status input_error(double *out_verdict, void **out_evidence, tangine_error *err) {
    return verdict(out_verdict, out_evidence, -1, tangine_value_error(err));
}

tangine_status tangstd_price_has_coupon(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                         void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    const tangstd_price_discount_spec *db;
    tangine_error *err = tangstd__price_discount_arg(ctx, specs, n_specs, &db);
    if (err) return input_error(out_verdict, out_evidence, err);
    double bp;
    err = tangstd__price_num_arg(ctx, specs, n_specs, "base-price", &bp);
    if (err) return input_error(out_verdict, out_evidence, err);
    tangine_value *cv = NULL;
    err = tangstd__arg_ptr(ctx, specs, n_specs, "coupons", TANGSTD_PRICE_COUPONS_TYPE, &cv);
    if (err) return input_error(out_verdict, out_evidence, err);
    const tangstd_price_coupon_slice *coupons = tangine_value_ptr_data(cv);
    bool hit = false;
    for (size_t i = 0; coupons && i < coupons->len && !hit; i++)
        hit = bp >= coupons->items[i].min_price;
    tangine_value_release(cv);
    if (hit) return verdict(out_verdict, out_evidence, 1, tangstd__price_discount_evidence(db));
    return verdict(out_verdict, out_evidence, -1, NULL);
}

tangine_status tangstd_price_is_member_level(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    char *membership = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "membership", &membership);
    if (err) return input_error(out_verdict, out_evidence, err);
    char *level = NULL;
    const tangstd_price_discount_spec *discount = NULL;
    tangstd_price_member_spec *mb = tangstd__price_find_member_spec(specs, n_specs);
    if (mb) {
        level = strdup(mb->level);
        discount = mb->discount;
        if (!level) err = tangine_errorf("out of memory");
    } else if ((err = tangstd__arg_string(ctx, specs, n_specs, "level", &level)) == NULL) {
        tangine_value *dv = NULL;
        err = tangstd__opt_ptr(ctx, specs, n_specs, "discount", TANGSTD_PRICE_DISCOUNT_SPEC_TYPE, &dv);
        if (dv) discount = tangine_value_ptr_data(dv);   /* 값은 spec·Context가 쥐고 있다 */
        tangine_value_release(dv);
    }
    if (err) {
        free(membership);
        free(level);
        return input_error(out_verdict, out_evidence, err);
    }
    bool match = membership[0] != '\0' && strcmp(membership, level) == 0;
    free(membership);
    free(level);
    if (!match) return verdict(out_verdict, out_evidence, -1, NULL);
    return verdict(out_verdict, out_evidence, 1, tangstd__price_discount_evidence(discount));
}

tangine_status tangstd_price_has_active_promotion(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                   void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    const tangstd_price_discount_spec *db;
    tangine_error *err = tangstd__price_discount_arg(ctx, specs, n_specs, &db);
    if (err) return input_error(out_verdict, out_evidence, err);
    tangine_value *pv = NULL;
    err = tangstd__arg_ptr(ctx, specs, n_specs, "promotions", TANGSTD_PRICE_PROMOTIONS_TYPE, &pv);
    if (err) return input_error(out_verdict, out_evidence, err);
    const tangstd_price_promotion_slice *promotions = tangine_value_ptr_data(pv);
    bool hit = false;
    for (size_t i = 0; promotions && i < promotions->len && !hit; i++) {
        const tangstd_price_promotion *p = &promotions->items[i];
        hit = p->active && strcmp(p->name ? p->name : "", db->name) == 0;
    }
    tangine_value_release(pv);
    if (hit) return verdict(out_verdict, out_evidence, 1, tangstd__price_discount_evidence(db));
    return verdict(out_verdict, out_evidence, -1, NULL);
}

tangine_status tangstd_price_is_already_discounted(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                    void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    tangine_value *meta = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "request-metadata", TANGINE_VALUE_MAP, &meta);
    if (err) return input_error(out_verdict, out_evidence, err);
    tangine_value *d = NULL;
    bool discounted = tangine_value_map_get(meta, "discounted", &d) && tangine_value_kind_of(d) == TANGINE_VALUE_BOOL &&
                      tangine_value_as_bool(d);
    tangine_value_release(meta);
    return verdict(out_verdict, out_evidence, discounted ? 1 : -1, NULL);
}

tangine_status tangstd_price_is_bulk_order(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                            void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    double q;
    tangine_error *err = tangstd__price_num_arg(ctx, specs, n_specs, "quantity", &q);
    if (err) return input_error(out_verdict, out_evidence, err);
    double min_qty;
    tangstd_price_bulk_order_spec *bs = tangstd__price_find_bulk_order_spec(specs, n_specs);
    if (bs) {
        min_qty = (double)bs->min_quantity;
    } else if ((err = tangstd__price_num_arg(ctx, specs, n_specs, "min-quantity", &min_qty)) != NULL) {
        return input_error(out_verdict, out_evidence, err);
    }
    return verdict(out_verdict, out_evidence, q < min_qty ? -1 : 1, NULL);
}
