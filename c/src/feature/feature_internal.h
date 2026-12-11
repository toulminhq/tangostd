#ifndef TANGOSTD_FEATURE_INTERNAL_H
#define TANGOSTD_FEATURE_INTERNAL_H

/* feature 패키지 안에서만 쓰는 함수(Go 비공개 함수 대응). 시험도 이 헤더를 읽는다. */

#include <tangostd/feature.h>

#include <stdint.h>

#include "../internal/internal.h"

/* Flags 실체(Go features map + order). 그래프는 차용. */
struct tangostd_feature_flags {
    char          **names;   /* 등록 순서(order) */
    toulmin_graph **graphs;  /* names[i]의 그래프 */
    size_t          n, cap;
};

/* argNum: 입력 name을 float64로 읽는다(FLOAT·INT). 빠짐·다른 형(nil 포함)·NaN·±Inf는 오류. */
toulmin_error *tangostd__feature_arg_num(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                         const char *name, double *out);
/* hashPercentage: FNV-1a 32비트 / 2^32 ∈ [0, 1). */
double tangostd__feature_hash_percentage(const char *user_id);
/* sameAttr: 같은 비교 가능 형이고 같으면 true. 둘 다 nil이면 true. 목록·맵·바이트·CtxRef는 늘 false. */
bool tangostd__feature_same_attr(const toulmin_value *a, const toulmin_value *b);
/* specOf[*XSpec]: specs에서 그 형의 첫 spec(차용). 없으면 NULL. */
tangostd_feature_region_spec     *tangostd__feature_region_spec_of(toulmin_spec *const *specs, size_t n);
tangostd_feature_attribute_spec  *tangostd__feature_attribute_spec_of(toulmin_spec *const *specs, size_t n);
tangostd_feature_percentage_spec *tangostd__feature_percentage_spec_of(toulmin_spec *const *specs, size_t n);
/* buildFeatureContext: 새 map_context(값 소멸자 toulmin_value_release)에 featureName·user·id·region·attributes.
   할당 실패 시 NULL. 호출자가 toulmin_map_context_destroy. */
toulmin_context *tangostd__feature_build_feature_context(const char *name, const tangostd_feature_user_context *uc);

#endif /* TANGOSTD_FEATURE_INTERNAL_H */
