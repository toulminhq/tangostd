#define _POSIX_C_SOURCE 200809L
#include "../../src/price/price_internal.h"

#include <stdlib.h>
#include <string.h>

/* ctx에 값을 넣는다(ctx가 소유). NULL 값(할당 실패)은 실패. */
static bool put(tangine_context *ctx, const char *key, tangine_value *v) {
    if (!v) return false;
    ctx->set(ctx, key, v);
    return true;
}

/* 맵 값(차용)을 retain해서 넣는다. NULL이면 빈 맵(Go의 nil 맵처럼 읽힌다). */
static tangine_value *map_or_empty(tangine_value *m) {
    return m ? tangine_value_retain(m) : tangine_value_map();
}

tangine_context *tangstd__price_build_price_context(const tangstd_price_purchase_request *req,
                                                     const tangstd_price_price_context *pc) {
    tangine_context *ctx = tangine_map_context_create();
    if (!ctx) return NULL;
    tangine_map_context_set_value_destructor(ctx, (void (*)(void *))tangine_value_release);
    bool ok = put(ctx, "productID", tangine_value_string(req->product_id)) &&
              put(ctx, "quantity", tangine_value_int(req->quantity)) &&
              put(ctx, "basePrice", tangine_value_float(req->base_price)) &&
              put(ctx, "requestMetadata", map_or_empty(req->metadata)) &&
              put(ctx, "user", pc->user ? tangine_value_retain(pc->user) : tangine_value_nil()) &&
              put(ctx, "membership", tangine_value_string(pc->membership)) &&
              put(ctx, "coupons", tangine_value_ptr(TANGSTD_PRICE_COUPONS_TYPE, (void *)&pc->coupons, NULL)) &&
              put(ctx, "promotions", tangine_value_ptr(TANGSTD_PRICE_PROMOTIONS_TYPE, (void *)&pc->promotions, NULL)) &&
              put(ctx, "metadata", map_or_empty(pc->metadata));
    if (!ok) {
        tangine_map_context_destroy(ctx);
        return NULL;
    }
    return ctx;
}
