#ifndef TANGOSTD_FEATURE_H
#define TANGOSTD_FEATURE_H

/* tangostd feature — Go github.com/toulminhq/tangobiz/go/feature 대응. 기능 공개 조건.

   규칙은 모두 toulmin_verdict_func 꼴이다: 해당하면 +1, 아니면 -1. 근거(*out_evidence)는 NULL(nil)이거나
   입력 오류를 담은 toulmin_value(toulmin_value_error)이고 호출자(엔진)가 toulmin_value_release로 놓는다.
   그래프에 올릴 때는 toulmin_graph_set_evidence_destructor(g, toulmin_value_release)를 건다.

   기준 Spec(RegionSpec, AttributeSpec, PercentageSpec): Go의 *RegionSpec 등. toulmin_spec을 첫 멤버로 품고
   base.data가 자기 자신을 가리킨다. 규칙에는 &s->base를 넘긴다(toulmin_rule_with 또는 specs 배열).
   규칙은 형(이 헤더의 생성자로 만든 것)으로 찾으며, 찾으면 이름 붙은 입력보다 앞선다.
   소유: _new가 만든 spec은 호출자가 _free로 놓는다(graph·specs 배열은 차용한다). */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- 기준 Spec --- */

/* RegionSpec{Region}. SpecName "RegionSpec". */
typedef struct tangostd_feature_region_spec {
    toulmin_spec base;
    char        *region;   /* 대상 지역 코드("KR", "US" 등). 소유 */
    char        *id_;      /* 규칙 ID용 정체성 문자열(내부) */
} tangostd_feature_region_spec;

/* AttributeSpec{Key, Value}. SpecName "AttributeSpec". */
typedef struct tangostd_feature_attribute_spec {
    toulmin_spec   base;
    char          *key;    /* 속성 키. 소유 */
    toulmin_value *value;  /* 맞출 값(any). 소유, NULL = nil */
    char          *id_;
} tangostd_feature_attribute_spec;

/* PercentageSpec{Percentage}. SpecName "PercentageSpec". */
typedef struct tangostd_feature_percentage_spec {
    toulmin_spec base;
    double       percentage; /* 배포 비율(0.0 ~ 1.0) */
    char        *id_;
} tangostd_feature_percentage_spec;

/* 생성자: 문자열은 복사한다(NULL = ""). value는 가져간다(NULL = nil). 할당 실패 시 NULL. */
tangostd_feature_region_spec     *tangostd_feature_region_spec_new(const char *region);
tangostd_feature_attribute_spec  *tangostd_feature_attribute_spec_new(const char *key, toulmin_value *value);
tangostd_feature_percentage_spec *tangostd_feature_percentage_spec_new(double percentage);
/* 해제. NULL 안전. */
void tangostd_feature_region_spec_free(tangostd_feature_region_spec *s);
void tangostd_feature_attribute_spec_free(tangostd_feature_attribute_spec *s);
void tangostd_feature_percentage_spec_free(tangostd_feature_percentage_spec *s);

/* SpecName(): "RegionSpec" / "AttributeSpec" / "PercentageSpec"(정적 문자열). */
const char *tangostd_feature_region_spec_spec_name(const tangostd_feature_region_spec *s);
const char *tangostd_feature_attribute_spec_spec_name(const tangostd_feature_attribute_spec *s);
const char *tangostd_feature_percentage_spec_spec_name(const tangostd_feature_percentage_spec *s);
/* Validate(): 문제없으면 NULL, 아니면 Go와 같은 메시지의 오류(호출자 toulmin_error_free).
   base.validate는 같은 판정을 TOULMIN_OK / TOULMIN_ERR_INVALID_ARG로 돌려준다. */
toulmin_error *tangostd_feature_region_spec_validate(const tangostd_feature_region_spec *s);
toulmin_error *tangostd_feature_attribute_spec_validate(const tangostd_feature_attribute_spec *s);
toulmin_error *tangostd_feature_percentage_spec_validate(const tangostd_feature_percentage_spec *s);

/* --- 규칙 (Funcs) --- */

/* IsBetaUser — in: beta bool(선택). beta가 true면 +1. 빠지면 false(근거 nil), bool이 아니면 -1(근거 오류). */
toulmin_status tangostd_feature_is_beta_user(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence);
/* IsInternalStaff — in: internal bool(선택). */
toulmin_status tangostd_feature_is_internal_staff(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* IsLegacyBrowser — in: legacy-browser bool(선택). */
toulmin_status tangostd_feature_is_legacy_browser(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* IsRegion — in: user-region string, region string(또는 RegionSpec). user-region == 대상 지역이면 +1. */
toulmin_status tangostd_feature_is_region(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence);
/* HasAttribute — in: attributes map[string]any, key string, value any(또는 AttributeSpec).
   attributes에 key가 있고 값이 value와 같은 비교 가능 형이며 같으면 +1(목록·맵·바이트는 맞지 않는다). */
toulmin_status tangostd_feature_has_attribute(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence);
/* IsUserInPercentage — in: user-id string, percentage float64(int64도 받음, 또는 PercentageSpec).
   FNV-1a(user-id)/2^32 < percentage면 +1. NaN·±Inf percentage는 입력 오류. */
toulmin_status tangostd_feature_is_user_in_percentage(toulmin_context *ctx, toulmin_spec *const *specs,
                                                      size_t n_specs, void *user_data, double *out_verdict,
                                                      void **out_evidence);

extern const toulmin_registry tangostd_feature_funcs;



/* UserContext: 요청마다의 사실. 모든 필드는 차용한다. NULL 문자열은 "", NULL 값은 nil이다.
   테스트에서는 ctx에 featureName, user, id, region, attributes 키로 넣는다. */
typedef struct tangostd_feature_user_context {
    toulmin_value *user;        /* any */
    const char    *id;
    const char    *region;
    toulmin_value *attributes;  /* map[string]any */
} tangostd_feature_user_context;


#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_FEATURE_H */
