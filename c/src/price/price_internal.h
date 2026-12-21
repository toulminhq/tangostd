#ifndef TANGSTD_PRICE_INTERNAL_H
#define TANGSTD_PRICE_INTERNAL_H

/* price 패키지 안에서만 쓰는 함수(공개 헤더 아님). Go의 비공개 함수 대응. */

#include <tangstd/price.h>

/* specs.Find(name).(*T): 이름이 같은 첫 spec이 그 형이면 그 구조체(차용), 아니면 NULL. */
tangstd_price_discount_spec   *tangstd__price_find_discount_spec(tangine_spec *const *specs, size_t n);
tangstd_price_member_spec     *tangstd__price_find_member_spec(tangine_spec *const *specs, size_t n);
tangstd_price_bulk_order_spec *tangstd__price_find_bulk_order_spec(tangine_spec *const *specs, size_t n);

/* numArg: 필수 수 입력(INT·FLOAT)을 double로. nil·수가 아닌 값·NaN·±Inf는 오류. */
tangine_error *tangstd__price_num_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                       const char *name, double *out);
/* discountArg: 붙은 타입 Spec DiscountSpec, 없으면 discount 입력. *out은 차용. */
tangine_error *tangstd__price_discount_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                            const tangstd_price_discount_spec **out);
/* calcDiscount */
double tangstd__price_calc_discount(double base_price, const tangstd_price_discount_spec *db);
/* buildPriceContext: 새 map_context(값 소멸자 tangine_value_release). 실패 시 NULL. */
tangine_context *tangstd__price_build_price_context(const tangstd_price_purchase_request *req,
                                                     const tangstd_price_price_context *pc);
/* 근거용 PTR "*price.DiscountSpec" 값(db 차용). db == NULL이면 NULL. */
tangine_value *tangstd__price_discount_evidence(const tangstd_price_discount_spec *db);

#endif /* TANGSTD_PRICE_INTERNAL_H */
