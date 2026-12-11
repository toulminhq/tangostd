#ifndef TANGOSTD_CRYPTO_H
#define TANGOSTD_CRYPTO_H

/* tangostd crypto — Go github.com/toulminhq/tangostd/go/crypto 대응.
   AES-GCM·SHA-256·HMAC-SHA1·난수는 OpenSSL libcrypto(-lcrypto)로 한다.
   TOTP는 pquerna/otp 기본값(RFC 6238: HMAC-SHA1, 30초, 6자리, 앞뒤 한 칸 허용)을 그대로 구현한다.
   rule·do의 소유 규칙은 toulmin.h 함수 계약 API를 따른다(출력은 toulmin_specs_set이 가져가고,
   rule 근거 *out_evidence는 호출자가 toulmin_value_release로 놓는다). */

#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

/* do: Encrypt — in: plaintext string, key string(32바이트 hex 64자, AES 키 크기 16·24·32바이트 허용)
   out: ciphertext string = base64(nonce(12) || sealed(암호문 + 태그 16)). Go와 같은 형식이라 서로 풀 수 있다.
   nonce는 호출마다 새 난수다. 실패: hex 오류, "crypto/aes: invalid key size N", 난수 실패. */
toulmin_error *tangostd_crypto_encrypt(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);

/* do: Decrypt — in: ciphertext string(Encrypt 형식), key string(hex) / out: plaintext string.
   실패: base64·hex 오류, 키 크기, "ciphertext too short", "cipher: message authentication failed". */
toulmin_error *tangostd_crypto_decrypt(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);

/* do: GenerateOTP — in: issuer string, account-name string / out: secret string(20바이트 base32, 패딩 없음),
   url string(otpauth://totp/<issuer>:<account>?algorithm=SHA1&digits=6&issuer=…&period=30&secret=…).
   실패: "Issuer must be set", "AccountName must be set", 난수 실패, 출력 쓰기 오류. */
toulmin_error *tangostd_crypto_generate_otp(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);

/* rule: VerifyOTP — in: code string, secret string(base32). 지금 시각(앞뒤 30초 포함)에 맞으면 +1(근거 NULL),
   아니면 -1 + 근거 오류 "invalid OTP code". 입력이 빠지거나 형이 다르면 -1 + 그 입력 오류. */
toulmin_status tangostd_crypto_verify_otp(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence);

/* do: HashToken — in: token string / out: hash string(SHA-256 소문자 hex 64자). */
toulmin_error *tangostd_crypto_hash_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);

extern const toulmin_registry tangostd_crypto_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_CRYPTO_H */
