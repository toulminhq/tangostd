#ifndef TANGOSTD_MODERATE_H
#define TANGOSTD_MODERATE_H

/* tangostd moderate — Go github.com/toulminhq/tangobiz/go/moderate 대응. 콘텐츠 분류 규칙.

   Context에 담는 값(형 태그):
     "moderate.Classifier" — PTR, data = tangostd_moderate_classifier *(입력 classifier)
   Context의 author·channel은 Go 구조체 대신 필드 이름을 키로 한 맵이다
   (C toulmin 경로는 맵만 따라간다): author {"ID","Verified","PostCount","TrustScore"},
   channel {"ID","Type","AgeGated"}. 그래서 Go와 같은 경로(["author","Verified"] 등)가 그대로 풀린다. */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- Action: Go string 형과 같은 값. 비교는 strcmp로 한다. --- */
#define TANGOSTD_MODERATE_ACTION_ALLOW "allow" /* verdict > 0.3 */
#define TANGOSTD_MODERATE_ACTION_FLAG  "flag"  /* 0 < verdict <= 0.3 */
#define TANGOSTD_MODERATE_ACTION_BLOCK "block" /* verdict <= 0 */

/* --- Classifier: Go interface → 함수 포인터 + self. predict == NULL이면 nil. --- */
#define TANGOSTD_MODERATE_CLASSIFIER_TYPE "moderate.Classifier"
typedef struct tangostd_moderate_classifier {
    double (*predict)(void *self, const char *text, const char *category);
    void *self;
} tangostd_moderate_classifier;

/* --- 데이터 형 (문자열·맵은 모두 차용) --- */
typedef struct tangostd_moderate_author {
    const char *id;
    bool        verified;
    int64_t     post_count;
    double      trust_score;
} tangostd_moderate_author;

typedef struct tangostd_moderate_channel {
    const char *id;
    const char *type;
    bool        age_gated;
} tangostd_moderate_channel;

typedef struct tangostd_moderate_content {
    const char        *body;
    const char *const *media_urls;   /* n_media_urls개 */
    size_t             n_media_urls;
    const char        *content_type;
    toulmin_value     *metadata;     /* map[string]any, NULL = nil */
} tangostd_moderate_content;

typedef struct tangostd_moderate_content_context {
    const tangostd_moderate_author  *author;   /* NULL = nil */
    const tangostd_moderate_channel *channel;  /* NULL = nil */
    toulmin_value                   *metadata; /* map[string]any, NULL = nil */
} tangostd_moderate_content_context;

/* --- 기준 Spec: toulmin_spec을 첫 멤버로 품는다. _init으로 vtable을 채운 뒤 필드를 바꿔도 된다.
   specs 배열에는 &spec.base를 넣는다. 해제할 것은 없다(classifier는 차용). --- */
typedef struct tangostd_moderate_classifier_spec {
    toulmin_spec                        base;
    const tangostd_moderate_classifier *classifier; /* NULL = nil */
    char                                id_buf[64];  /* 규칙 ID용(내부) */
} tangostd_moderate_classifier_spec;

typedef struct tangostd_moderate_trust_score_spec {
    toulmin_spec base;
    double       min_score;
    char         id_buf[64];
} tangostd_moderate_trust_score_spec;

typedef struct tangostd_moderate_min_posts_spec {
    toulmin_spec base;
    int64_t      min_posts;
    char         id_buf[64];
} tangostd_moderate_min_posts_spec;

void tangostd_moderate_classifier_spec_init(tangostd_moderate_classifier_spec *s, const tangostd_moderate_classifier *c);
void tangostd_moderate_trust_score_spec_init(tangostd_moderate_trust_score_spec *s, double min_score);
void tangostd_moderate_min_posts_spec_init(tangostd_moderate_min_posts_spec *s, int64_t min_posts);

/* SpecName / Validate. Validate는 문제없으면 NULL, 아니면 오류(호출자 free). */
const char    *tangostd_moderate_classifier_spec_spec_name(const tangostd_moderate_classifier_spec *s);
toulmin_error *tangostd_moderate_classifier_spec_validate(const tangostd_moderate_classifier_spec *s);
const char    *tangostd_moderate_trust_score_spec_spec_name(const tangostd_moderate_trust_score_spec *s);
toulmin_error *tangostd_moderate_trust_score_spec_validate(const tangostd_moderate_trust_score_spec *s);
const char    *tangostd_moderate_min_posts_spec_spec_name(const tangostd_moderate_min_posts_spec *s);
toulmin_error *tangostd_moderate_min_posts_spec_validate(const tangostd_moderate_min_posts_spec *s);

/* --- rules: 언제나 TOULMIN_OK. 근거(*out_evidence)는 toulmin_value *(호출자 release, NULL = nil). --- */
/* in: verified bool(선택, 없으면 false) */
toulmin_status tangostd_moderate_is_verified_user(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: trust-score, min-score(수: float64·int64). TrustScoreSpec이 있으면 그 MinScore */
toulmin_status tangostd_moderate_is_trusted_user(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence);
/* in: body string, classifier(ClassifierSpec 우선). category string, threshold float64. 근거는 점수 또는 오류. */
toulmin_status tangostd_moderate_classification_exceeds(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                      void *user_data, double *out_verdict, void **out_evidence);
/* in: channel-type string == "news" */
toulmin_status tangostd_moderate_is_news_context(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence);
/* in: channel-type string == "education" */
toulmin_status tangostd_moderate_is_educational(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* in: age-gated bool(선택) */
toulmin_status tangostd_moderate_is_adult_channel(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: post-count, min-posts(수). MinPostsSpec이 있으면 그 MinPosts */
toulmin_status tangostd_moderate_has_min_posts(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);

extern const toulmin_registry tangostd_moderate_funcs;


#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_MODERATE_H */
