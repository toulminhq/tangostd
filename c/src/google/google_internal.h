#ifndef TANGOSTD_GOOGLE_INTERNAL_H
#define TANGOSTD_GOOGLE_INTERNAL_H

/* google 패키지 안에서 나눠 쓰는 비공개 함수(Go 소문자 함수 대응). 시험도 이 헤더를 쓴다. */

#include <tangostd/google.h>

#include <stdbool.h>
#include <stdint.h>

#define TANGOSTD__GOOGLE_DEFAULT_BASE_URL "https://oauth2.googleapis.com"
#define TANGOSTD__GOOGLE_MAX_TOKEN_LEN    4096
#define TANGOSTD__GOOGLE_MAX_BODY_LEN     (1 << 20)
#define TANGOSTD__GOOGLE_REQUEST_TIMEOUT  5.0 /* 초 */

/* tokeninfo 응답(문자열은 소유, 빈 값도 "") */
typedef struct tangostd__google_tokeninfo {
    char *iss, *aud, *sub, *email, *email_verified, *exp, *name;
} tangostd__google_tokeninfo;
void tangostd__google_tokeninfo_clear(tangostd__google_tokeninfo *t);

/* 클레임 규칙(Go rule_*.go). verdict 규칙 함수라 Funcs 검사에 걸리지 않게 static이고 이 표로 내보낸다. */
typedef struct tangostd__google_rules {
    toulmin_verdict_func google_vouches;
    toulmin_verdict_func audience_mismatch;
    toulmin_verdict_func unexpected_issuer;
    toulmin_verdict_func invalid_exp;
    toulmin_verdict_func token_expired;
    toulmin_verdict_func email_not_verified;
    toulmin_verdict_func missing_identity;
} tangostd__google_rules;
extern const tangostd__google_rules tangostd__google_rule_table;

/* claimsGraph: checkClaims가 평가할 그래프를 만드는 함수(Go 패키지 변수 claimsGraph 대응, 시험이 바꾼다).
   checkClaims는 부를 때마다 새로 만들고 평가 뒤 해제한다. */
extern toulmin_graph *(*tangostd__google_claims_graph)(void);
toulmin_graph *tangostd__google_new_claims_graph(void);

/* checkClaims: info(MAP 또는 NULL, 차용)를 clientID로 확인해 {sub, email, display-name} 맵을 *out에(호출자 release). */
toulmin_error *tangostd__google_check_claims(const toulmin_value *info, const char *client_id, toulmin_value **out);
/* firstRebuttal: 활성 counter 중 근거가 error인 첫 항목의 메시지로 새 오류, 없으면 "google: claims rejected" */
toulmin_error *tangostd__google_first_rebuttal(const toulmin_trace_entry *trace, size_t n);
/* claim: m[key]가 문자열이면 그 값(차용), 아니면 "" */
const char *tangostd__google_claim(const toulmin_value *m, const char *key);
/* claimsFact: ctx "tokeninfo" 맵의 claim */
const char *tangostd__google_claims_fact(toulmin_context *ctx, const char *key);
/* claimsExp: ParseInt(TrimSpace(exp)) */
bool tangostd__google_claims_exp(toulmin_context *ctx, int64_t *exp);
/* identityParts: sub·email을 다듬어 *out_sub·*out_email(호출자 free, NULL이면 버림), *out_at, 반환 ok */
bool tangostd__google_identity_parts(const char *sub, const char *email, char **out_sub, char **out_email,
                                     long *out_at);

bool tangostd__google_is_base64url_part(const char *part, size_t n);
bool tangostd__google_is_jwt_shape(const char *token);
/* baseURL: 호출자 free */
char *tangostd__google_base_url(const char *env_name);
/* allowedTokeninfoURL: url을 파싱해 허용 여부. 파싱 실패는 false + *parse_err(호출자 free, NULL 가능) */
bool tangostd__google_allowed_tokeninfo_url(const char *url, toulmin_error **parse_err);
/* getTokeninfo: *out은 성공 때만 채운다(호출자 tangostd__google_tokeninfo_clear) */
toulmin_error *tangostd__google_get_tokeninfo(const char *base, const char *token, tangostd__google_tokeninfo *out);
/* currentClient: 지금 클라이언트를 *out에 복사. 없으면 false */
bool tangostd__google_current_client(tangostd_google_client *out);

/* ASCII 공백 다듬기(strings.TrimSpace의 ASCII 부분). 호출자 free */
char *tangostd__google_trim_space(const char *s);

#endif /* TANGOSTD_GOOGLE_INTERNAL_H */
