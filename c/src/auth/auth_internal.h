#ifndef TANGSTD_AUTH_INTERNAL_H
#define TANGSTD_AUTH_INTERNAL_H

/* auth 패키지 안에서만 쓰는 함수(Go의 비공개 함수 대응, 접두사 tangstd__auth_). */

#include <tangstd/auth.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* refreshTyp: 모든 refresh token의 `typ` claim */
#define TANGSTD__AUTH_REFRESH_TYP "refresh"
/* minSecretLen: HS256 서명 비밀의 최소 바이트 수 */
#define TANGSTD__AUTH_MIN_SECRET_LEN 32

/* currentConfig의 스냅샷(문자열 소유, NULL 없음). tangstd__auth_config_free로 놓는다. */
typedef struct tangstd__auth_config {
    char   *secret_env;
    int64_t access_ttl;
    int64_t refresh_ttl;
    char   *mode;
} tangstd__auth_config;

/* currentConfig: 읽기 잠금 아래에서 전역 Config를 복사한다. */
void tangstd__auth_current_config(tangstd__auth_config *out);
void tangstd__auth_config_free(tangstd__auth_config *c);

/* jwtSecret: getenv(cfg->secret_env). 성공하면 *out은 새 문자열(호출자 free). */
tangine_error *tangstd__auth_jwt_secret(const tangstd__auth_config *cfg, char **out);
/* claimsToMap: claims(any, NULL = nil)를 JSON 왕복으로 맵으로 바꾼다(정수는 INT 그대로).
   nil은 빈 맵. JSON 객체가 아니면 오류. *out은 호출자 release. */
tangine_error *tangstd__auth_claims_to_map(const tangine_value *in, tangine_value **out);
/* signToken: claims + exp(now+ttl) + jti(16 난수 바이트 hex), ttl_name이 "RefreshTTL"이면 typ=refresh를
   넣어 HS256 JWT로 서명한다. *out_token은 호출자 free, *out_exp_ns는 만료 시각(유닉스 나노초). */
tangine_error *tangstd__auth_sign_token(const tangstd__auth_config *cfg, int64_t ttl, const char *ttl_name,
                                         const tangine_value *claims, char **out_token, int64_t *out_exp_ns);
/* parseToken: HS256 서명·exp(필수)·nbf를 검증하고 claim 맵을 돌려준다(정수는 INT). *out은 호출자 release. */
tangine_error *tangstd__auth_parse_token(const char *token, tangine_value **out);
/* refreshTokenHash: sha256 hex(64자, 소문자). 호출자 free. 할당 실패 시 NULL. */
char *tangstd__auth_refresh_token_hash(const char *token);
/* sha256 hex of n bytes (호출자 free) */
char *tangstd__auth_sha256_hex(const void *p, size_t n);
/* crypto/rand.Read: 실패하면 Go처럼 프로세스를 멈춘다(abort). */
void tangstd__auth_rand_bytes(unsigned char *p, size_t n);

#endif /* TANGSTD_AUTH_INTERNAL_H */
