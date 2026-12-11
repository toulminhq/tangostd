#ifndef TANGOSTD_MFA_H
#define TANGOSTD_MFA_H

/* tangostd mfa — Go github.com/toulminhq/tangostd/go/mfa 대응 (TOTP RFC 6238 + 백업 코드).

   모든 함수는 key-env(64자 hex 마스터 키를 담은 환경 변수 이름)와 domain(키·AAD를 앱마다 가르는
   표지)을 입력으로 받는다. 마스터 키는 부를 때마다 getenv로 읽는다.
   암호 연산은 OpenSSL libcrypto(HMAC-SHA1/SHA256, AES-256-GCM, RAND_bytes)로 한다.
   출력은 toulmin_specs_set으로 쓰므로 ctx는 toulmin_value_release를 값 소멸자로 등록한
   map_context여야 한다. 실패하면 오류(호출자 toulmin_error_free)를 돌려준다. */

#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

/* NewTotpSecret — in: user-id int64(> 0), account-name, issuer, key-env, domain
   out: secret(base32, 패딩 없음), secret-enc("v1:" + base64(nonce || AES-256-GCM 암호문)), otpauth-uri */
toulmin_error *tangostd_mfa_new_totp_secret(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                            void *user_data);
/* CheckTotp — in: user-id int64, secret-enc, code(공백 무시), last-used-step int64, key-env, domain
   out: failed bool, step int64. 복호화 실패는 오류(실패한 코드가 아니다). */
toulmin_error *tangostd_mfa_check_totp(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                       void *user_data);
/* GenerateBackupCodes — in: user-id int64, key-env, domain
   out: codes []string(서로 다른 "xxxxx-xxxxx" 10개), hashes []string(같은 순서의 HashBackupCode 해시) */
toulmin_error *tangostd_mfa_generate_backup_codes(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data);
/* HashBackupCode — in: user-id int64, code(대소문자·하이픈·공백·탭 무시), key-env, domain
   out: hash(hex HMAC-SHA256 of "<user-id>:<정규화한 코드>") */
toulmin_error *tangostd_mfa_hash_backup_code(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data);

extern const toulmin_registry tangostd_mfa_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_MFA_H */
