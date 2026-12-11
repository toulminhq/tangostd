#define _POSIX_C_SOURCE 200809L
#include "price_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* 판정과 근거를 내고 TOULMIN_OK를 돌려준다. */
static toulmin_status verdict(double *out_verdict, void **out_evidence, double v, toulmin_value *ev) {
    *out_verdict = v;
    *out_evidence = ev;
    return TOULMIN_OK;
}

/* 입력 오류: -1, 근거는 오류 값 */
static toulmin_status input_error(double *out_verdict, void **out_evidence, toulmin_error *err) {
    return verdict(out_verdict, out_evidence, -1, toulmin_value_error(err));
}

toulmin_status tangostd_price_has_coupon(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                         void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    const tangostd_price_discount_spec *db;
    toulmin_error *err = tangostd__price_discount_arg(ctx, specs, n_specs, &db);
    if (err) return input_error(out_verdict, out_evidence, err);
    double bp;
    err = tangostd__price_num_arg(ctx, specs, n_specs, "base-price", &bp);
    if (err) return input_error(out_verdict, out_evidence, err);
    toulmin_value *cv = NULL;
    err = tangostd__arg_ptr(ctx, specs, n_specs, "coupons", TANGOSTD_PRICE_COUPONS_TYPE, &cv);
    if (err) return input_error(out_verdict, out_evidence, err);
    const tangostd_price_coupon_slice *coupons = toulmin_value_ptr_data(cv);
    bool hit = false;
    for (size_t i = 0; coupons && i < coupons->len && !hit; i++)
        hit = bp >= coupons->items[i].min_price;
    toulmin_value_release(cv);
    if (hit) return verdict(out_verdict, out_evidence, 1, tangostd__price_discount_evidence(db));
    return verdict(out_verdict, out_evidence, -1, NULL);
}

toulmin_status tangostd_price_is_member_level(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    char *membership = NULL;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "membership", &membership);
    if (err) return input_error(out_verdict, out_evidence, err);
    char *level = NULL;
    const tangostd_price_discount_spec *discount = NULL;
    tangostd_price_member_spec *mb = tangostd__price_find_member_spec(specs, n_specs);
    if (mb) {
        level = strdup(mb->level);
        discount = mb->discount;
        if (!level) err = toulmin_errorf("out of memory");
    } else if ((err = tangostd__arg_string(ctx, specs, n_specs, "level", &level)) == NULL) {
        toulmin_value *dv = NULL;
        err = tangostd__opt_ptr(ctx, specs, n_specs, "discount", TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE, &dv);
        if (dv) discount = toulmin_value_ptr_data(dv);   /* 값은 spec·Context가 쥐고 있다 */
        toulmin_value_release(dv);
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
    return verdict(out_verdict, out_evidence, 1, tangostd__price_discount_evidence(discount));
}

toulmin_status tangostd_price_has_active_promotion(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                   void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    const tangostd_price_discount_spec *db;
    toulmin_error *err = tangostd__price_discount_arg(ctx, specs, n_specs, &db);
    if (err) return input_error(out_verdict, out_evidence, err);
    toulmin_value *pv = NULL;
    err = tangostd__arg_ptr(ctx, specs, n_specs, "promotions", TANGOSTD_PRICE_PROMOTIONS_TYPE, &pv);
    if (err) return input_error(out_verdict, out_evidence, err);
    const tangostd_price_promotion_slice *promotions = toulmin_value_ptr_data(pv);
    bool hit = false;
    for (size_t i = 0; promotions && i < promotions->len && !hit; i++) {
        const tangostd_price_promotion *p = &promotions->items[i];
        hit = p->active && strcmp(p->name ? p->name : "", db->name) == 0;
    }
    toulmin_value_release(pv);
    if (hit) return verdict(out_verdict, out_evidence, 1, tangostd__price_discount_evidence(db));
    return verdict(out_verdict, out_evidence, -1, NULL);
}

toulmin_status tangostd_price_is_already_discounted(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                    void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *meta = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "request-metadata", TOULMIN_VALUE_MAP, &meta);
    if (err) return input_error(out_verdict, out_evidence, err);
    toulmin_value *d = NULL;
    bool discounted = toulmin_value_map_get(meta, "discounted", &d) && toulmin_value_kind_of(d) == TOULMIN_VALUE_BOOL &&
                      toulmin_value_as_bool(d);
    toulmin_value_release(meta);
    return verdict(out_verdict, out_evidence, discounted ? 1 : -1, NULL);
}

toulmin_status tangostd_price_is_bulk_order(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                            void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    double q;
    toulmin_error *err = tangostd__price_num_arg(ctx, specs, n_specs, "quantity", &q);
    if (err) return input_error(out_verdict, out_evidence, err);
    double min_qty;
    tangostd_price_bulk_order_spec *bs = tangostd__price_find_bulk_order_spec(specs, n_specs);
    if (bs) {
        min_qty = (double)bs->min_quantity;
    } else if ((err = tangostd__price_num_arg(ctx, specs, n_specs, "min-quantity", &min_qty)) != NULL) {
        return input_error(out_verdict, out_evidence, err);
    }
    return verdict(out_verdict, out_evidence, q < min_qty ? -1 : 1, NULL);
}
