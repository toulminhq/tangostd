#define _POSIX_C_SOURCE 200809L
#include "price_internal.h"

#include <stdlib.h>
#include <string.h>

/* ctx에 값을 넣는다(ctx가 소유). NULL 값(할당 실패)은 실패. */
static bool put(toulmin_context *ctx, const char *key, toulmin_value *v) {
    if (!v) return false;
    ctx->set(ctx, key, v);
    return true;
}

/* 맵 값(차용)을 retain해서 넣는다. NULL이면 빈 맵(Go의 nil 맵처럼 읽힌다). */
static toulmin_value *map_or_empty(toulmin_value *m) {
    return m ? toulmin_value_retain(m) : toulmin_value_map();
}

toulmin_context *tangostd__price_build_price_context(const tangostd_price_purchase_request *req,
                                                     const tangostd_price_price_context *pc) {
    toulmin_context *ctx = toulmin_map_context_create();
    if (!ctx) return NULL;
    toulmin_map_context_set_value_destructor(ctx, (void (*)(void *))toulmin_value_release);
    bool ok = put(ctx, "productID", toulmin_value_string(req->product_id)) &&
              put(ctx, "quantity", toulmin_value_int(req->quantity)) &&
              put(ctx, "basePrice", toulmin_value_float(req->base_price)) &&
              put(ctx, "requestMetadata", map_or_empty(req->metadata)) &&
              put(ctx, "user", pc->user ? toulmin_value_retain(pc->user) : toulmin_value_nil()) &&
              put(ctx, "membership", toulmin_value_string(pc->membership)) &&
              put(ctx, "coupons", toulmin_value_ptr(TANGOSTD_PRICE_COUPONS_TYPE, (void *)&pc->coupons, NULL)) &&
              put(ctx, "promotions", toulmin_value_ptr(TANGOSTD_PRICE_PROMOTIONS_TYPE, (void *)&pc->promotions, NULL)) &&
              put(ctx, "metadata", map_or_empty(pc->metadata));
    if (!ok) {
        toulmin_map_context_destroy(ctx);
        return NULL;
    }
    return ctx;
}

tangostd_price_pricer *tangostd_price_new_pricer(toulmin_graph *g, const tangostd_price_discount_spec *total_cap) {
    tangostd_price_pricer *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    p->graph = g;
    p->total_cap = total_cap;
    return p;
}

void tangostd_price_pricer_free(tangostd_price_pricer *p) { free(p); }

void tangostd_price_price_result_free(tangostd_price_price_result *r) {
    if (!r) return;
    free(r->applied_discounts);
    free(r->trace);
    toulmin_results_destroy(r->results_);
    if (r->ctx_) toulmin_map_context_destroy(r->ctx_);
    free(r);
}

toulmin_error *tangostd_price_pricer_evaluate(const tangostd_price_pricer *p, const tangostd_price_purchase_request *req,
                                              const tangostd_price_price_context *pctx,
                                              tangostd_price_price_result **out) {
    *out = NULL;
    tangostd_price_price_result *r = calloc(1, sizeof *r);
    if (!r) return toulmin_errorf("out of memory");
    r->ctx_ = tangostd__price_build_price_context(req, pctx);
    if (!r->ctx_) {
        tangostd_price_price_result_free(r);
        return toulmin_errorf("out of memory");
    }
    toulmin_eval_option opt = {TOULMIN_MATRIX, true, false};
    if (toulmin_graph_evaluate(p->graph, r->ctx_, &opt, &r->results_) != TOULMIN_OK) {
        toulmin_error *err = toulmin_errorf("%s", toulmin_graph_last_error(p->graph));
        tangostd_price_price_result_free(r);
        return err;
    }
    size_t n = 0;
    const toulmin_eval_result *items = toulmin_results_items(r->results_, &n);
    size_t n_trace = 0;
    for (size_t i = 0; i < n; i++) n_trace += items[i].n_trace;
    r->trace = n_trace ? calloc(n_trace, sizeof *r->trace) : NULL;
    r->applied_discounts = n ? calloc(n, sizeof *r->applied_discounts) : NULL;
    if ((n_trace && !r->trace) || (n && !r->applied_discounts)) {
        tangostd_price_price_result_free(r);
        return toulmin_errorf("out of memory");
    }
    double total = 0;
    for (size_t i = 0; i < n; i++) {
        if (items[i].n_trace) memcpy(r->trace + r->n_trace, items[i].trace, items[i].n_trace * sizeof *r->trace);
        r->n_trace += items[i].n_trace;
        if (items[i].verdict <= 0) continue;
        const char *t = toulmin_value_ptr_type(items[i].evidence);
        if (!t || strcmp(t, TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE) != 0) continue;
        const tangostd_price_discount_spec *db = toulmin_value_ptr_data(items[i].evidence);
        if (!db) continue;
        total += tangostd__price_calc_discount(req->base_price, db);
        r->applied_discounts[r->n_applied_discounts++] = db;
    }
    if (p->total_cap && p->total_cap->max > 0 && total > p->total_cap->max) total = p->total_cap->max;
    if (total > req->base_price) total = req->base_price;
    r->base_price = req->base_price;
    r->total_discount = total;
    r->final_price = req->base_price - total;
    *out = r;
    return NULL;
}
