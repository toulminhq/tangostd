#ifndef TANGSTD_MODERATE_INTERNAL_H
#define TANGSTD_MODERATE_INTERNAL_H

/* moderate 패키지 안에서만 쓰는 함수(Go의 비공개 함수 argNum, classify, specOf, buildModerateContext 대응). */

#include <tangstd/moderate.h>

/* argNum: 수 입력(FLOAT·INT)을 double로 읽는다. 빠짐·nil·그 밖의 형·NaN·무한은 오류(호출자 free). */
tangine_error *tangstd__moderate_arg_num(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          const char *name, double *out);

/* classify: body를 읽고 ClassifierSpec(우선) 또는 입력 "classifier"의 Predict(body, category)를 돌려준다. */
tangine_error *tangstd__moderate_classify(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                           const char *category, double *out);

/* specOf[*T]: specs에서 그 형인 첫 spec(없으면 NULL). 형은 vtable 함수 포인터로 가린다. */
const tangstd_moderate_classifier_spec  *tangstd__moderate_classifier_spec_of(tangine_spec *const *specs, size_t n);
const tangstd_moderate_trust_score_spec *tangstd__moderate_trust_score_spec_of(tangine_spec *const *specs, size_t n);
const tangstd_moderate_min_posts_spec   *tangstd__moderate_min_posts_spec_of(tangine_spec *const *specs, size_t n);

/* buildModerateContext: 새 map_context(값 소멸자 tangine_value_release). content·cc는 NULL이면 영값.
   할당 실패 시 NULL. 호출자가 tangine_map_context_destroy. */
tangine_context *tangstd__moderate_build_context(const tangstd_moderate_content *content,
                                                  const tangstd_moderate_content_context *cc);

#endif /* TANGSTD_MODERATE_INTERNAL_H */
