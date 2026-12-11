#ifndef TANGOSTD_PRICE_H
#define TANGOSTD_PRICE_H

/* tangostd price — Go github.com/toulminhq/tangostd/go/price 대응 (할인 rule + Pricer).

   형 태그(toulmin_value_ptr의 type, Go %T와 같다):
     TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE  "*price.DiscountSpec"  data = tangostd_price_discount_spec *
     TANGOSTD_PRICE_COUPONS_TYPE        "[]price.Coupon"       data = tangostd_price_coupon_slice *
     TANGOSTD_PRICE_PROMOTIONS_TYPE     "[]price.Promotion"    data = tangostd_price_promotion_slice *
   map[string]any는 TOULMIN_VALUE_MAP, 수는 TOULMIN_VALUE_INT(int64·int) 또는 TOULMIN_VALUE_FLOAT.

   타입 Spec(DiscountSpec, MemberSpec, BulkOrderSpec)은 toulmin_spec을 첫 멤버 base로 품는다.
   toulmin_rule_with(r, &s->base)로 붙인다(graph는 차용 — spec은 graph보다 오래 살아야 한다).
   spec의 name()은 SpecName()과 같고, validate()는 Validate()가 오류면 TOULMIN_ERR_INVALID_ARG,
   id()는 Go 규칙 ID처럼 SpecName + JSON(필드)이다.

   rule 근거(evidence): toulmin_value *(호출자 toulmin_value_release, graph에서는
   toulmin_graph_set_evidence_destructor(g, toulmin_value_release)). 할인 근거는
   PTR "*price.DiscountSpec" 값이고 그 DiscountSpec은 차용이다(붙인 spec·입력 값이 근거보다 오래 살아야 한다).
   입력 오류는 toulmin_value_error(err). 근거 없음(Go nil)은 NULL. */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TANGOSTD_PRICE_DISCOUNT_SPEC_TYPE "*price.DiscountSpec"
#define TANGOSTD_PRICE_COUPONS_TYPE       "[]price.Coupon"
#define TANGOSTD_PRICE_PROMOTIONS_TYPE    "[]price.Promotion"

/* --- DiscountSpec: 할인 판정 기준. Rate와 Fixed를 함께 쓸 수 있고 Min/Max가 결과를 묶는다. ---
   필드는 만든 뒤 바꿔도 되지만, 규칙에 붙인 뒤 바꾸면 규칙 ID는 다시 계산되지 않는다(Go와 같다). */
typedef struct tangostd_price_discount_spec {
    toulmin_spec base;   /* name() = "DiscountSpec", data = 자기 자신 */
    char  *name;         /* 할인 이름("SAVE30", "basic", "blackfriday"). 소유 */
    double rate;         /* 비율 할인(0.3 = 30%). 0 = 안 씀 */
    double fixed;        /* 고정 금액 할인(5000). 0 = 안 씀 */
    double min;          /* 최소 할인 보장. 0 = 없음 */
    double max;          /* 최대 할인 상한. 0 = 없음 */
    char  *id_;          /* 내부: 규칙 ID 조합용 정체성 문자열 */
} tangostd_price_discount_spec;

/* &DiscountSpec{...}. name은 복사한다(NULL = ""). 할당 실패 시 NULL. */
tangostd_price_discount_spec *tangostd_price_discount_spec_new(const char *name, double rate, double fixed,
                                                               double min, double max);
void           tangostd_price_discount_spec_free(tangostd_price_discount_spec *s);   /* NULL 안전 */
/* SpecName(): "DiscountSpec" */
const char    *tangostd_price_discount_spec_spec_name(const tangostd_price_discount_spec *s);
/* Validate(): Rate가 [0,1] 밖이거나 Fixed < 0이면 오류(호출자 toulmin_error_free). */
toulmin_error *tangostd_price_discount_spec_validate(const tangostd_price_discount_spec *s);

/* --- MemberSpec: IsMemberLevel의 타입 Spec --- */
typedef struct tangostd_price_member_spec {
    toulmin_spec base;                       /* name() = "MemberSpec" */
    char *level;                             /* 맞출 등급("basic", "gold", "vip"). 소유 */
    tangostd_price_discount_spec *discount;  /* 맞으면 줄 할인. 차용, NULL 가능 */
    char *id_;
} tangostd_price_member_spec;

tangostd_price_member_spec *tangostd_price_member_spec_new(const char *level, tangostd_price_discount_spec *discount);
void           tangostd_price_member_spec_free(tangostd_price_member_spec *s);       /* discount는 놓지 않는다 */
const char    *tangostd_price_member_spec_spec_name(const tangostd_price_member_spec *s);   /* "MemberSpec" */
/* Validate(): Level이 비면 오류. */
toulmin_error *tangostd_price_member_spec_validate(const tangostd_price_member_spec *s);

/* --- BulkOrderSpec: IsBulkOrder의 타입 Spec --- */
typedef struct tangostd_price_bulk_order_spec {
    toulmin_spec base;      /* name() = "BulkOrderSpec" */
    int64_t min_quantity;   /* 대량 주문 최소 수량 */
    char *id_;
} tangostd_price_bulk_order_spec;

tangostd_price_bulk_order_spec *tangostd_price_bulk_order_spec_new(int64_t min_quantity);
void           tangostd_price_bulk_order_spec_free(tangostd_price_bulk_order_spec *s);
const char    *tangostd_price_bulk_order_spec_spec_name(const tangostd_price_bulk_order_spec *s);  /* "BulkOrderSpec" */
/* Validate(): MinQuantity <= 0이면 오류. */
toulmin_error *tangostd_price_bulk_order_spec_validate(const tangostd_price_bulk_order_spec *s);

/* --- Coupon / Promotion 과 그 슬라이스(문자열은 차용) --- */
typedef struct tangostd_price_coupon { const char *code; double min_price; } tangostd_price_coupon;
typedef struct tangostd_price_promotion { const char *name; bool active; } tangostd_price_promotion;
typedef struct tangostd_price_coupon_slice { const tangostd_price_coupon *items; size_t len; } tangostd_price_coupon_slice;
typedef struct tangostd_price_promotion_slice { const tangostd_price_promotion *items; size_t len; } tangostd_price_promotion_slice;

/* --- PurchaseRequest / PriceContext (모든 포인터는 차용) --- */
typedef struct tangostd_price_purchase_request {
    const char    *product_id;  /* NULL = "" */
    int64_t        quantity;
    double         base_price;
    toulmin_value *metadata;    /* map[string]any. NULL = nil 맵(빈 맵처럼 읽힌다) */
} tangostd_price_purchase_request;

typedef struct tangostd_price_price_context {
    toulmin_value *user;        /* any. NULL = nil */
    const char    *membership;  /* NULL = "" */
    tangostd_price_coupon_slice    coupons;
    tangostd_price_promotion_slice promotions;
    toulmin_value *metadata;    /* map[string]any. NULL = nil 맵 */
} tangostd_price_price_context;

/* --- PriceResult --- */
typedef struct tangostd_price_price_result {
    double base_price;
    double total_discount;
    double final_price;
    const tangostd_price_discount_spec **applied_discounts;  /* 배열은 소유, 원소는 차용 */
    size_t n_applied_discounts;
    toulmin_trace_entry *trace;                              /* 배열은 소유, 원소 속 포인터는 아래 둘·graph 차용 */
    size_t n_trace;
    toulmin_context *ctx_;      /* 내부: 평가에 쓴 Context(trace의 ground) */
    toulmin_results *results_;  /* 내부: 평가 결과(근거 소유) */
} tangostd_price_price_result;

/* graph보다 먼저 놓는다. NULL 안전. */
void tangostd_price_price_result_free(tangostd_price_price_result *r);

/* --- Pricer: 할인 판정 + 최종 가격 계산 --- */
typedef struct tangostd_price_pricer {
    toulmin_graph *graph;                         /* 차용 */
    const tangostd_price_discount_spec *total_cap; /* 차용, NULL = 상한 없음 */
} tangostd_price_pricer;

/* NewPricer. 할당 실패 시 NULL. */
tangostd_price_pricer *tangostd_price_new_pricer(toulmin_graph *g, const tangostd_price_discount_spec *total_cap);
void tangostd_price_pricer_free(tangostd_price_pricer *p);   /* graph·total_cap은 놓지 않는다 */
/* Evaluate: 그래프를 trace로 평가해 근거가 DiscountSpec인 결과의 할인을 더하고, total_cap.Max(> 0)와
   기본가로 묶는다. 그래프의 근거는 toulmin_value *(또는 NULL)여야 하고 graph에는
   toulmin_value_release를 근거 소멸자로 건다. req·pctx는 결과를 놓을 때까지 살아 있어야 한다.
   성공: NULL + *out(호출자 tangostd_price_price_result_free). 실패: 오류 + *out = NULL. */
toulmin_error *tangostd_price_pricer_evaluate(const tangostd_price_pricer *p, const tangostd_price_purchase_request *req,
                                              const tangostd_price_price_context *pctx, tangostd_price_price_result **out);

/* --- rule (toulmin_verdict_func). 언제나 TOULMIN_OK. --- */
/* HasCoupon — in: base-price float64, coupons []Coupon, discount *DiscountSpec(또는 타입 Spec DiscountSpec) */
toulmin_status tangostd_price_has_coupon(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                         void *user_data, double *out_verdict, void **out_evidence);
/* IsMemberLevel — in: membership string, level string, discount *DiscountSpec(선택) 또는 타입 Spec MemberSpec */
toulmin_status tangostd_price_is_member_level(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence);
/* HasActivePromotion — in: promotions []Promotion, discount *DiscountSpec(또는 타입 Spec DiscountSpec) */
toulmin_status tangostd_price_has_active_promotion(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                   void *user_data, double *out_verdict, void **out_evidence);
/* IsAlreadyDiscounted — in: request-metadata map[string]any */
toulmin_status tangostd_price_is_already_discounted(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                    void *user_data, double *out_verdict, void **out_evidence);
/* IsBulkOrder — in: quantity int64, min-quantity int64(또는 타입 Spec BulkOrderSpec) */
toulmin_status tangostd_price_is_bulk_order(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                            void *user_data, double *out_verdict, void **out_evidence);

extern const toulmin_registry tangostd_price_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_PRICE_H */
