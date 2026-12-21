#ifndef TANGSTD_FEATURE_INTERNAL_H
#define TANGSTD_FEATURE_INTERNAL_H

/* feature 패키지 안에서만 쓰는 함수(Go 비공개 함수 대응). 시험도 이 헤더를 읽는다. */

#include <tangstd/feature.h>

#include <stdint.h>

#include "../internal/internal.h"


/* argNum: 입력 name을 float64로 읽는다(FLOAT·INT). 빠짐·다른 형(nil 포함)·NaN·±Inf는 오류. */
tangine_error *tangstd__feature_arg_num(tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                         const char *name, double *out);
/* hashPercentage: FNV-1a 32비트 / 2^32 ∈ [0, 1). */
double tangstd__feature_hash_percentage(const char *user_id);
/* sameAttr: 같은 비교 가능 형이고 같으면 true. 둘 다 nil이면 true. 목록·맵·바이트·CtxRef는 늘 false. */
bool tangstd__feature_same_attr(const tangine_value *a, const tangine_value *b);
/* specOf[*XSpec]: specs에서 그 형의 첫 spec(차용). 없으면 NULL. */
tangstd_feature_region_spec     *tangstd__feature_region_spec_of(tangine_spec *const *specs, size_t n);
tangstd_feature_attribute_spec  *tangstd__feature_attribute_spec_of(tangine_spec *const *specs, size_t n);
tangstd_feature_percentage_spec *tangstd__feature_percentage_spec_of(tangine_spec *const *specs, size_t n);
/* buildFeatureContext: 새 map_context(값 소멸자 tangine_value_release)에 featureName·user·id·region·attributes.
   할당 실패 시 NULL. 호출자가 tangine_map_context_destroy. */
tangine_context *tangstd__feature_build_feature_context(const char *name, const tangstd_feature_user_context *uc);

#endif /* TANGSTD_FEATURE_INTERNAL_H */
