#ifndef TANGOSTD_MODERATE_INTERNAL_H
#define TANGOSTD_MODERATE_INTERNAL_H

/* moderate 패키지 안에서만 쓰는 함수(Go의 비공개 함수 argNum, classify, specOf, buildModerateContext 대응). */

#include <tangostd/moderate.h>

/* argNum: 수 입력(FLOAT·INT)을 double로 읽는다. 빠짐·nil·그 밖의 형·NaN·무한은 오류(호출자 free). */
toulmin_error *tangostd__moderate_arg_num(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          const char *name, double *out);

/* classify: body를 읽고 ClassifierSpec(우선) 또는 입력 "classifier"의 Predict(body, category)를 돌려준다. */
toulmin_error *tangostd__moderate_classify(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                           const char *category, double *out);

/* specOf[*T]: specs에서 그 형인 첫 spec(없으면 NULL). 형은 vtable 함수 포인터로 가린다. */
const tangostd_moderate_classifier_spec  *tangostd__moderate_classifier_spec_of(toulmin_spec *const *specs, size_t n);
const tangostd_moderate_trust_score_spec *tangostd__moderate_trust_score_spec_of(toulmin_spec *const *specs, size_t n);
const tangostd_moderate_min_posts_spec   *tangostd__moderate_min_posts_spec_of(toulmin_spec *const *specs, size_t n);

/* buildModerateContext: 새 map_context(값 소멸자 toulmin_value_release). content·cc는 NULL이면 영값.
   할당 실패 시 NULL. 호출자가 toulmin_map_context_destroy. */
toulmin_context *tangostd__moderate_build_context(const tangostd_moderate_content *content,
                                                  const tangostd_moderate_content_context *cc);

#endif /* TANGOSTD_MODERATE_INTERNAL_H */
