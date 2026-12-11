#ifndef TANGOSTD_MFA_INTERNAL_H
#define TANGOSTD_MFA_INTERNAL_H

/* mfa 패키지 안에서만 쓰는 함수(공개 헤더 아님). Go의 비공개 함수 대응. */

#include <tangostd/mfa.h>

#include <stddef.h>
#include <stdint.h>

#define TANGOSTD__MFA_TOTP_DIGITS 6
#define TANGOSTD__MFA_TOTP_PERIOD 30
#define TANGOSTD__MFA_ENC_PREFIX "v1:"
#define TANGOSTD__MFA_BACKUP_CODE_COUNT 10
#define TANGOSTD__MFA_KEY_LEN 32

/* 난수원(Go crypto/rand.Reader 대응). 기본은 OpenSSL RAND_bytes. 성공 1. 시험이 바꾼다. */
extern int (*tangostd__mfa_rand_hook)(unsigned char *buf, size_t n);

/* keyInputs: key-env, domain(호출자 free 둘 다). 실패 시 둘 다 NULL. */
toulmin_error *tangostd__mfa_key_inputs(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                        char **key_env, char **domain);
/* masterKey: getenv(key_env)를 TrimSpace 후 hex 32바이트로 */
toulmin_error *tangostd__mfa_master_key(const char *key_env, unsigned char out[TANGOSTD__MFA_KEY_LEN]);
/* subKey: HMAC-SHA256(master, domain + " mfa " + purpose) */
toulmin_error *tangostd__mfa_sub_key(const char *key_env, const char *domain, const char *purpose,
                                     unsigned char out[TANGOSTD__MFA_KEY_LEN]);
/* secretAAD: domain + "-totp-secret:" + user_id (호출자 free) */
char *tangostd__mfa_secret_aad(const char *domain, int64_t user_id);
/* encryptSecret: "v1:" + base64(nonce || ct || tag) (호출자 free) */
toulmin_error *tangostd__mfa_encrypt_secret(const char *key_env, const char *domain, int64_t user_id,
                                            const unsigned char *raw, size_t n, char **out);
/* decryptSecret: 평문(호출자 free)과 길이 */
toulmin_error *tangostd__mfa_decrypt_secret(const char *key_env, const char *domain, int64_t user_id, const char *enc,
                                            unsigned char **out, size_t *out_n);
/* totpCode: HOTP(key, step), 6자리 + NUL */
void    tangostd__mfa_totp_code(const unsigned char *key, size_t key_n, int64_t step, char out[7]);
/* matchStep: cur-1..cur+1 중 last_used 초과 단계에서 마지막으로 맞은 단계, 없으면 -1 */
int64_t tangostd__mfa_match_step(const unsigned char *key, size_t key_n, const char *code, int64_t cur, int64_t last_used);
/* normalizeBackupCode (호출자 free) */
char *tangostd__mfa_normalize_backup_code(const char *code);
/* backupHash: hex HMAC-SHA256(key, "<user_id>:<normalized>") (호출자 free) */
char *tangostd__mfa_backup_hash(const unsigned char *key, size_t key_n, int64_t user_id, const char *normalized);
/* base32(패딩 없음), alphabet은 32자. 호출자 free. */
char *tangostd__mfa_b32_encode(const unsigned char *p, size_t n, const char *alphabet);

#define TANGOSTD__MFA_B32_STD "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567"
#define TANGOSTD__MFA_B32_LOWER "abcdefghijklmnopqrstuvwxyz234567"

#endif /* TANGOSTD_MFA_INTERNAL_H */
