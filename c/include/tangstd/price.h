#ifndef TANGSTD_PRICE_H
#define TANGSTD_PRICE_H

/* tangstd price — Go github.com/tangine/tangbiz/go/pkg/price 대응. 할인 규칙과 금액 계산.

   형 태그(tangine_value_ptr의 type, Go %T와 같다):
     TANGSTD_PRICE_DISCOUNT_SPEC_TYPE  "*price.DiscountSpec"  data = tangstd_price_discount_spec *
     TANGSTD_PRICE_COUPONS_TYPE        "[]price.Coupon"       data = tangstd_price_coupon_slice *
     TANGSTD_PRICE_PROMOTIONS_TYPE     "[]price.Promotion"    data = tangstd_price_promotion_slice *
   map[string]any는 TANGINE_VALUE_MAP, 수는 TANGINE_VALUE_INT(int64·int) 또는 TANGINE_VALUE_FLOAT.

   타입 Spec(DiscountSpec, MemberSpec, BulkOrderSpec)은 tangine_spec을 첫 멤버 base로 품는다.
   tangine_rule_with(r, &s->base)로 붙인다(graph는 차용 — spec은 graph보다 오래 살아야 한다).
   spec의 name()은 SpecName()과 같고, validate()는 Validate()가 오류면 TANGINE_ERR_INVALID_ARG,
   id()는 Go 규칙 ID처럼 SpecName + JSON(필드)이다.

   rule 근거(evidence): tangine_value *(호출자 tangine_value_release, graph에서는
   tangine_graph_set_evidence_destructor(g, tangine_value_release)). 할인 근거는
   PTR "*price.DiscountSpec" 값이고 그 DiscountSpec은 차용이다(붙인 spec·입력 값이 근거보다 오래 살아야 한다).
   입력 오류는 tangine_value_error(err). 근거 없음(Go nil)은 NULL. */

#include <tangine/tangine.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TANGSTD_PRICE_DISCOUNT_SPEC_TYPE "*price.DiscountSpec"
#define TANGSTD_PRICE_COUPONS_TYPE       "[]price.Coupon"
#define TANGSTD_PRICE_PROMOTIONS_TYPE    "[]price.Promotion"

/* --- DiscountSpec: 할인 판정 기준. Rate와 Fixed를 함께 쓸 수 있고 Min/Max가 결과를 묶는다. ---
   필드는 만든 뒤 바꿔도 되지만, 규칙에 붙인 뒤 바꾸면 규칙 ID는 다시 계산되지 않는다(Go와 같다). */
typedef struct tangstd_price_discount_spec {
    tangine_spec base;   /* name() = "DiscountSpec", data = 자기 자신 */
    char  *name;         /* 할인 이름("SAVE30", "basic", "blackfriday"). 소유 */
    double rate;         /* 비율 할인(0.3 = 30%). 0 = 안 씀 */
    double fixed;        /* 고정 금액 할인(5000). 0 = 안 씀 */
    double min;          /* 최소 할인 보장. 0 = 없음 */
    double max;          /* 최대 할인 상한. 0 = 없음 */
    char  *id_;          /* 내부: 규칙 ID 조합용 정체성 문자열 */
} tangstd_price_discount_spec;

/* &DiscountSpec{...}. name은 복사한다(NULL = ""). 할당 실패 시 NULL. */
tangstd_price_discount_spec *tangstd_price_discount_spec_new(const char *name, double rate, double fixed,
                                                               double min, double max);
void           tangstd_price_discount_spec_free(tangstd_price_discount_spec *s);   /* NULL 안전 */
/* SpecName(): "DiscountSpec" */
const char    *tangstd_price_discount_spec_spec_name(const tangstd_price_discount_spec *s);
/* Validate(): Rate가 [0,1] 밖이거나 Fixed < 0이면 오류(호출자 tangine_error_free). */
tangine_error *tangstd_price_discount_spec_validate(const tangstd_price_discount_spec *s);

/* --- MemberSpec: IsMemberLevel의 타입 Spec --- */
typedef struct tangstd_price_member_spec {
    tangine_spec base;                       /* name() = "MemberSpec" */
    char *level;                             /* 맞출 등급("basic", "gold", "vip"). 소유 */
    tangstd_price_discount_spec *discount;  /* 맞으면 줄 할인. 차용, NULL 가능 */
    char *id_;
} tangstd_price_member_spec;

tangstd_price_member_spec *tangstd_price_member_spec_new(const char *level, tangstd_price_discount_spec *discount);
void           tangstd_price_member_spec_free(tangstd_price_member_spec *s);       /* discount는 놓지 않는다 */
const char    *tangstd_price_member_spec_spec_name(const tangstd_price_member_spec *s);   /* "MemberSpec" */
/* Validate(): Level이 비면 오류. */
tangine_error *tangstd_price_member_spec_validate(const tangstd_price_member_spec *s);

/* --- BulkOrderSpec: IsBulkOrder의 타입 Spec --- */
typedef struct tangstd_price_bulk_order_spec {
    tangine_spec base;      /* name() = "BulkOrderSpec" */
    int64_t min_quantity;   /* 대량 주문 최소 수량 */
    char *id_;
} tangstd_price_bulk_order_spec;

tangstd_price_bulk_order_spec *tangstd_price_bulk_order_spec_new(int64_t min_quantity);
void           tangstd_price_bulk_order_spec_free(tangstd_price_bulk_order_spec *s);
const char    *tangstd_price_bulk_order_spec_spec_name(const tangstd_price_bulk_order_spec *s);  /* "BulkOrderSpec" */
/* Validate(): MinQuantity <= 0이면 오류. */
tangine_error *tangstd_price_bulk_order_spec_validate(const tangstd_price_bulk_order_spec *s);

/* --- Coupon / Promotion 과 그 슬라이스(문자열은 차용) --- */
typedef struct tangstd_price_coupon { const char *code; double min_price; } tangstd_price_coupon;
typedef struct tangstd_price_promotion { const char *name; bool active; } tangstd_price_promotion;
typedef struct tangstd_price_coupon_slice { const tangstd_price_coupon *items; size_t len; } tangstd_price_coupon_slice;
typedef struct tangstd_price_promotion_slice { const tangstd_price_promotion *items; size_t len; } tangstd_price_promotion_slice;

/* --- PurchaseRequest / PriceContext (모든 포인터는 차용) --- */
typedef struct tangstd_price_purchase_request {
    const char    *product_id;  /* NULL = "" */
    int64_t        quantity;
    double         base_price;
    tangine_value *metadata;    /* map[string]any. NULL = nil 맵(빈 맵처럼 읽힌다) */
} tangstd_price_purchase_request;

typedef struct tangstd_price_price_context {
    tangine_value *user;        /* any. NULL = nil */
    const char    *membership;  /* NULL = "" */
    tangstd_price_coupon_slice    coupons;
    tangstd_price_promotion_slice promotions;
    tangine_value *metadata;    /* map[string]any. NULL = nil 맵 */
} tangstd_price_price_context;

/* --- rule (tangine_verdict_func). 언제나 TANGINE_OK. --- */
/* HasCoupon — in: base-price float64, coupons []Coupon, discount *DiscountSpec(또는 타입 Spec DiscountSpec) */
tangine_status tangstd_price_has_coupon(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                         void *user_data, double *out_verdict, void **out_evidence);
/* IsMemberLevel — in: membership string, level string, discount *DiscountSpec(선택) 또는 타입 Spec MemberSpec */
tangine_status tangstd_price_is_member_level(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence);
/* HasActivePromotion — in: promotions []Promotion, discount *DiscountSpec(또는 타입 Spec DiscountSpec) */
tangine_status tangstd_price_has_active_promotion(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                   void *user_data, double *out_verdict, void **out_evidence);
/* IsAlreadyDiscounted — in: request-metadata map[string]any */
tangine_status tangstd_price_is_already_discounted(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                    void *user_data, double *out_verdict, void **out_evidence);
/* IsBulkOrder — in: quantity int64, min-quantity int64(또는 타입 Spec BulkOrderSpec) */
tangine_status tangstd_price_is_bulk_order(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                            void *user_data, double *out_verdict, void **out_evidence);

tangine_error *tangstd_price_calculate_discount(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud);
tangine_error *tangstd_price_sum_discounts(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud);
tangine_error *tangstd_price_cap_discount(tangine_context *ctx, tangine_spec *const *specs, size_t n, void *ud);

extern const tangine_registry tangstd_price_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_PRICE_H */
