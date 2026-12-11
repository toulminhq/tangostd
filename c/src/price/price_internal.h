#ifndef TANGOSTD_PRICE_INTERNAL_H
#define TANGOSTD_PRICE_INTERNAL_H

/* price 패키지 안에서만 쓰는 함수(공개 헤더 아님). Go의 비공개 함수 대응. */

#include <tangostd/price.h>

/* specs.Find(name).(*T): 이름이 같은 첫 spec이 그 형이면 그 구조체(차용), 아니면 NULL. */
tangostd_price_discount_spec   *tangostd__price_find_discount_spec(toulmin_spec *const *specs, size_t n);
tangostd_price_member_spec     *tangostd__price_find_member_spec(toulmin_spec *const *specs, size_t n);
tangostd_price_bulk_order_spec *tangostd__price_find_bulk_order_spec(toulmin_spec *const *specs, size_t n);

/* numArg: 필수 수 입력(INT·FLOAT)을 double로. nil·수가 아닌 값·NaN·±Inf는 오류. */
toulmin_error *tangostd__price_num_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                       const char *name, double *out);
/* discountArg: 붙은 타입 Spec DiscountSpec, 없으면 discount 입력. *out은 차용. */
toulmin_error *tangostd__price_discount_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                            const tangostd_price_discount_spec **out);
/* calcDiscount */
double tangostd__price_calc_discount(double base_price, const tangostd_price_discount_spec *db);
/* buildPriceContext: 새 map_context(값 소멸자 toulmin_value_release). 실패 시 NULL. */
toulmin_context *tangostd__price_build_price_context(const tangostd_price_purchase_request *req,
                                                     const tangostd_price_price_context *pc);
/* 근거용 PTR "*price.DiscountSpec" 값(db 차용). db == NULL이면 NULL. */
toulmin_value *tangostd__price_discount_evidence(const tangostd_price_discount_spec *db);

#endif /* TANGOSTD_PRICE_INTERNAL_H */
