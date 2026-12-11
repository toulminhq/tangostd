#ifndef TANGOSTD_GOOGLE_H
#define TANGOSTD_GOOGLE_H

/* tangostd google — Go github.com/toulminhq/tangostd/go/google 대응.
   FetchTokeninfo: Google ID 토큰을 tokeninfo 엔드포인트로 확인한다(HTTP GET은 주입한 클라이언트로).
   ValidateClaims: tokeninfo 클레임(aud·iss·exp·email-verified·sub·email)을 toulmin 그래프로 판정한다.
   둘 다 거절은 tangostd_errors_wrap(401, "", "", 원인)이고, 입력 오류는 상태 없는 보통 오류다. */

#include <toulmin/toulmin.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Go *http.Client 자리: GET 하나를 하는 주입 클라이언트.
   get은 url에 GET을 보내고(timeout_seconds 안에) 상태 코드와 본문(malloc, 호출자 free)을 돌려준다.
   전송 실패면 오류를 돌려준다(그때 *out_body는 NULL). self는 get에 그대로 넘어간다. */
typedef struct tangostd_google_client {
    void *self;
    toulmin_error *(*get)(void *self, const char *url, double timeout_seconds, int *out_status, char **out_body,
                          size_t *out_len);
} tangostd_google_client;

/* Init — FetchTokeninfo가 쓸 클라이언트를 정한다(*c를 복사해 둔다, 뮤텍스로 보호).
   NULL이면 클라이언트 없음: C에는 http.DefaultClient가 없어서 FetchTokeninfo의 요청은 전송 오류(401)가 된다. */
void tangostd_google_init(const tangostd_google_client *c);

/* do: FetchTokeninfo — in: id-token string, base-url-env string(선택). out: tokeninfo map[string]any
   (iss, aud, sub, email, email-verified, exp, name). */
toulmin_error *tangostd_google_fetch_tokeninfo(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data);
/* do: ValidateClaims — in: tokeninfo map[string]any, client-id-env string. out: google map[string]any
   (sub, email, display-name). */
toulmin_error *tangostd_google_validate_claims(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data);

extern const toulmin_registry tangostd_google_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_GOOGLE_H */
