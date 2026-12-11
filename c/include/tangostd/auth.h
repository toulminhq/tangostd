#ifndef TANGOSTD_AUTH_H
#define TANGOSTD_AUTH_H

/* tangostd auth — Go github.com/toulminhq/tangostd/go/auth 대응.
   JWT(HS256) 발급·검증, refresh token 회전, bcrypt 비밀번호 해시. 순수 crypto(DB 없음).
   JWT는 OpenSSL HMAC-SHA256, bcrypt는 libxcrypt(crypt_rn, crypt_gensalt_rn)로 한다.
   gin·net/http에 묶인 쿠키 도우미(SetAuthCookies, ClearAuthCookies, Extract*FromCookie)와
   CookieAttrs는 옮기지 않았다. */

#include <toulmin/toulmin.h>

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* DummyHash: bcrypt.GenerateFromPassword("dummy", DefaultCost=10). 없는 계정 경로에서도
   VerifyPassword가 같은 bcrypt 비용을 쓰게 하는 값이다. */
#define TANGOSTD_AUTH_DUMMY_HASH "$2a$10$N9qo8uLOickgx2ZMRZoMyeIjZAgcfl7p92ldGxad68LJZdL17lhWy"

/* ErrNoPasswordHash: password-hash가 비었을 때 VerifyPassword 근거 오류의 형 태그.
   메시지는 "auth: no password hash". 근거는 호출마다 새로 만든 오류이므로 포인터 비교(errors.Is)
   대신 toulmin_error_as(err, TANGOSTD_AUTH_ERR_NO_PASSWORD_HASH)로 가린다. */
#define TANGOSTD_AUTH_ERR_NO_PASSWORD_HASH "auth.ErrNoPasswordHash"

/* Config — JWT 발급·검증 설정. 비밀 값이 아니라 환경 변수 이름(secret_env)만 두고, 발급·검증
   때마다 getenv로 읽는다(재설정 없이 비밀 교체). 기간은 time.Duration처럼 나노초.
   mode는 Go Config.Mode("cookie" | "bearer" | "hybrid" | "")를 그대로 담는다(쿠키 도우미를
   옮기지 않아 이 포트 안에서는 읽는 곳이 없다). 문자열 NULL은 ""로 본다. */
typedef struct tangostd_auth_config {
    const char *secret_env;
    int64_t     access_ttl;   /* ns */
    int64_t     refresh_ttl;  /* ns */
    const char *mode;
} tangostd_auth_config;

/* Configure: 패키지 전역 설정을 바꾼다(마지막 호출이 이긴다, 읽기·쓰기 잠금).
   문자열은 복사한다(차용). cfg == NULL이면 영값 Config. 복사할 메모리가 없으면 그 문자열은 ""로 둔다. */
void tangostd_auth_configure(const tangostd_auth_config *cfg);

/* --- Funcs (TANGO 호출 함수) ---
   rule 근거(*out_evidence)는 toulmin_value *(호출자가 toulmin_value_release), 없으면 NULL.
   do 출력은 toulmin_specs_set으로 쓴다(시각 출력은 TOULMIN_VALUE_TIME). */

/* do: HashPassword — in: password string / out: hashed-password string (bcrypt $2a$, cost 10).
   72바이트를 넘는 비밀번호는 "bcrypt: password length exceeds 72 bytes". */
toulmin_error *tangostd_auth_hash_password(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* rule: VerifyPassword — in: password-hash string(선택), password string. 일치 +1, 아니면 -1.
   해시가 비었으면 DummyHash로 같은 시간을 쓰고 -1 + ErrNoPasswordHash 근거. 그 밖 -1 근거는
   bcrypt 오류(Go와 같은 메시지) 또는 입력 오류. */
toulmin_status tangostd_auth_verify_password(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence);
/* do: GenerateResetToken — NewOpaqueToken과 같다(ssac 이름 유지). */
toulmin_error *tangostd_auth_generate_reset_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: NewOpaqueToken — out: token(32 난수 바이트의 hex 64자), hash(token의 SHA-256 hex). */
toulmin_error *tangostd_auth_new_opaque_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: IssueToken — in: claims any(선택, JSON 객체가 되는 값) / out: access-token string,
   expires-at time.Time(= now + access_ttl, `exp`). */
toulmin_error *tangostd_auth_issue_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: RefreshToken — IssueToken을 refresh_ttl로(typ = "refresh"). out: refresh-token, expires-at, hash. */
toulmin_error *tangostd_auth_refresh_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: HashRefreshToken — in: token / out: hash(sha256 hex). */
toulmin_error *tangostd_auth_hash_refresh_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: VerifyToken — in: token / out: claims map[string]any(정수는 INT, 그 밖 수는 FLOAT).
   HS256만, 서명·만료(exp 필수)·typ != "refresh"를 검사한다. */
toulmin_error *tangostd_auth_verify_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: RefreshRotate — in: refresh-token / out: claims, old-hash, access-token, refresh-token,
   refresh-hash, expires-at(새 refresh token의 만료). 저장소를 건드리지 않는다. */
toulmin_error *tangostd_auth_refresh_rotate(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);

extern const toulmin_registry tangostd_auth_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_AUTH_H */
