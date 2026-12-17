#define _POSIX_C_SOURCE 200809L
#include "../../src/price/price_internal.h"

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
