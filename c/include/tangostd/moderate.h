#ifndef TANGOSTD_MODERATE_H
#define TANGOSTD_MODERATE_H

/* tangostd moderate — Go github.com/toulminhq/tangostd/go/moderate 대응.
   콘텐츠 검열 규칙(rule 9개)과 Moderator(그래프 평가 → allow/flag/block).
   net/http 미들웨어 Guard·ExtractFunc는 옮기지 않았다.

   Context에 담는 값(형 태그):
     "moderate.Classifier" — PTR, data = tangostd_moderate_classifier *(입력 classifier)
   Moderator가 만드는 Context의 author·channel은 Go 구조체 대신 필드 이름을 키로 한 맵이다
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
/* in: body string, classifier(ClassifierSpec 우선). 근거는 점수(float) 또는 오류. 기준: > 0.8 */
toulmin_status tangostd_moderate_contains_hate_speech(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                      void *user_data, double *out_verdict, void **out_evidence);
/* 기준: > 0.7 */
toulmin_status tangostd_moderate_contains_spam(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);
/* 기준: > 0.8 */
toulmin_status tangostd_moderate_contains_nsfw(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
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

/* --- Moderator --- */
typedef struct tangostd_moderate_moderator tangostd_moderate_moderator;

/* ReviewResult. trace는 전체 결과의 trace(차용, 결과를 놓을 때까지 유효). */
typedef struct tangostd_moderate_review_result {
    bool                       allowed;
    double                     verdict;
    const char                *action;  /* TANGOSTD_MODERATE_ACTION_* */
    const toulmin_trace_entry *trace;
    size_t                     n_trace;
    /* 내부: trace를 가진 평가 결과와 Context */
    toulmin_results           *results_;
    toulmin_context           *ctx_;
} tangostd_moderate_review_result;

/* NewModerator: g는 차용(Moderator보다 오래 살아야 한다). 할당 실패 시 NULL. */
tangostd_moderate_moderator *tangostd_moderate_new_moderator(toulmin_graph *g);
void                         tangostd_moderate_moderator_free(tangostd_moderate_moderator *m);
/* Review: 그래프를 trace와 함께 평가한다. verdict > 0.3 → allow, > 0 → flag, 그 밖 → block.
   결과가 없으면 block, verdict -1. 성공: NULL + *out(호출자가 tangostd_moderate_review_result_free).
   실패: 오류(그래프 last_error 메시지) + *out = NULL. content·cctx 필드는 Context로 복사된다. */
toulmin_error *tangostd_moderate_moderator_review(tangostd_moderate_moderator *m,
                                                  const tangostd_moderate_content *content,
                                                  const tangostd_moderate_content_context *cctx,
                                                  tangostd_moderate_review_result **out);
void tangostd_moderate_review_result_free(tangostd_moderate_review_result *r);

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_MODERATE_H */
