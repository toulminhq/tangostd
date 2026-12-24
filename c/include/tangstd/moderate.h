#ifndef TANGSTD_MODERATE_H
#define TANGSTD_MODERATE_H

/* tangstd moderate — Go github.com/tangine/tangbiz/go/pkg/moderate 대응. 콘텐츠 분류 규칙.

   Context에 담는 값(형 태그):
     "moderate.Classifier" — PTR, data = tangstd_moderate_classifier *(입력 classifier)
   Context의 author·channel은 Go 구조체 대신 필드 이름을 키로 한 맵이다
   (C tangine 경로는 맵만 따라간다): author {"ID","Verified","PostCount","TrustScore"},
   channel {"ID","Type","AgeGated"}. 그래서 Go와 같은 경로(["author","Verified"] 등)가 그대로 풀린다. */

#include <tangine/tangine.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- Action: Go string 형과 같은 값. 비교는 strcmp로 한다. --- */
#define TANGSTD_MODERATE_ACTION_ALLOW "allow" /* verdict > 0.3 */
#define TANGSTD_MODERATE_ACTION_FLAG  "flag"  /* 0 < verdict <= 0.3 */
#define TANGSTD_MODERATE_ACTION_BLOCK "block" /* verdict <= 0 */

/* --- Classifier: Go interface → 함수 포인터 + self. predict == NULL이면 nil. --- */
#define TANGSTD_MODERATE_CLASSIFIER_TYPE "moderate.Classifier"
typedef struct tangstd_moderate_classifier {
    double (*predict)(void *self, const char *text, const char *category);
    void *self;
} tangstd_moderate_classifier;

/* --- 데이터 형 (문자열·맵은 모두 차용) --- */
typedef struct tangstd_moderate_author {
    const char *id;
    bool        verified;
    int64_t     post_count;
    double      trust_score;
} tangstd_moderate_author;

typedef struct tangstd_moderate_channel {
    const char *id;
    const char *type;
    bool        age_gated;
} tangstd_moderate_channel;

typedef struct tangstd_moderate_content {
    const char        *body;
    const char *const *media_urls;   /* n_media_urls개 */
    size_t             n_media_urls;
    const char        *content_type;
    tangine_value     *metadata;     /* map[string]any, NULL = nil */
} tangstd_moderate_content;

typedef struct tangstd_moderate_content_context {
    const tangstd_moderate_author  *author;   /* NULL = nil */
    const tangstd_moderate_channel *channel;  /* NULL = nil */
    tangine_value                   *metadata; /* map[string]any, NULL = nil */
} tangstd_moderate_content_context;

/* --- 기준 Spec: tangine_spec을 첫 멤버로 품는다. _init으로 vtable을 채운 뒤 필드를 바꿔도 된다.
   specs 배열에는 &spec.base를 넣는다. 해제할 것은 없다(classifier는 차용). --- */
typedef struct tangstd_moderate_classifier_spec {
    tangine_spec                        base;
    const tangstd_moderate_classifier *classifier; /* NULL = nil */
    char                                id_buf[64];  /* 규칙 ID용(내부) */
} tangstd_moderate_classifier_spec;

typedef struct tangstd_moderate_trust_score_spec {
    tangine_spec base;
    double       min_score;
    char         id_buf[64];
} tangstd_moderate_trust_score_spec;

typedef struct tangstd_moderate_min_posts_spec {
    tangine_spec base;
    int64_t      min_posts;
    char         id_buf[64];
} tangstd_moderate_min_posts_spec;

void tangstd_moderate_classifier_spec_init(tangstd_moderate_classifier_spec *s, const tangstd_moderate_classifier *c);
void tangstd_moderate_trust_score_spec_init(tangstd_moderate_trust_score_spec *s, double min_score);
void tangstd_moderate_min_posts_spec_init(tangstd_moderate_min_posts_spec *s, int64_t min_posts);

/* SpecName / Validate. Validate는 문제없으면 NULL, 아니면 오류(호출자 free). */
const char    *tangstd_moderate_classifier_spec_spec_name(const tangstd_moderate_classifier_spec *s);
tangine_error *tangstd_moderate_classifier_spec_validate(const tangstd_moderate_classifier_spec *s);
const char    *tangstd_moderate_trust_score_spec_spec_name(const tangstd_moderate_trust_score_spec *s);
tangine_error *tangstd_moderate_trust_score_spec_validate(const tangstd_moderate_trust_score_spec *s);
const char    *tangstd_moderate_min_posts_spec_spec_name(const tangstd_moderate_min_posts_spec *s);
tangine_error *tangstd_moderate_min_posts_spec_validate(const tangstd_moderate_min_posts_spec *s);

/* --- rules: 언제나 TANGINE_OK. 근거(*out_evidence)는 tangine_value *(호출자 release, NULL = nil). --- */
/* in: verified bool(선택, 없으면 false) */
tangine_status tangstd_moderate_is_verified_user(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: trust-score, min-score(수: float64·int64). TrustScoreSpec이 있으면 그 MinScore */
tangine_status tangstd_moderate_is_trusted_user(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence);
/* in: body string, classifier(ClassifierSpec 우선). category string, threshold float64. 근거는 점수 또는 오류. */
tangine_status tangstd_moderate_classification_exceeds(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                      void *user_data, double *out_verdict, void **out_evidence);
/* in: channel-type string == "news" */
tangine_status tangstd_moderate_is_news_context(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence);
/* in: channel-type string == "education" */
tangine_status tangstd_moderate_is_educational(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* in: age-gated bool(선택) */
tangine_status tangstd_moderate_is_adult_channel(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: post-count, min-posts(수). MinPostsSpec이 있으면 그 MinPosts */
tangine_status tangstd_moderate_has_min_posts(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);

extern const tangine_registry tangstd_moderate_funcs;


#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_MODERATE_H */
