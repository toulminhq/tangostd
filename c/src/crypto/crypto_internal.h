#ifndef TANGOSTD_CRYPTO_INTERNAL_H
#define TANGOSTD_CRYPTO_INTERNAL_H

/* crypto 패키지 안에서만 쓰는 도우미(공개 헤더 아님, 접두사 tangostd__crypto_). */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* crypto/rand.Reader 대응. NULL이면 OpenSSL RAND_bytes. 시험이 rand.Reader를 바꿔 끼우듯 바꿀 수 있다.
   실패하면 오류를 돌려준다(호출자 free). */
extern toulmin_error *(*tangostd__crypto_rand_hook)(unsigned char *p, size_t n);
toulmin_error *tangostd__crypto_rand(unsigned char *p, size_t n);

/* hex.DecodeString — 오류 메시지는 Go와 같다. 성공 시 *out(호출자 free). */
toulmin_error *tangostd__crypto_hex_decode(const char *s, size_t n, unsigned char **out, size_t *out_n);
/* base64.StdEncoding.DecodeString — "illegal base64 data at input byte N"까지 Go와 같다. */
toulmin_error *tangostd__crypto_base64_decode(const char *s, size_t n, unsigned char **out, size_t *out_n);

/* base32.StdEncoding.WithPadding(NoPadding).EncodeToString (호출자 free, 실패 NULL) */
char *tangostd__crypto_base32_encode(const unsigned char *p, size_t n);

/* hotp.GenerateCodeCustom(SHA1, 6자리)의 TOTP판: totp.GenerateCode(secret, t)와 같은 6자리 코드를 out에 쓴다.
   secret을 base32로 풀지 못하면 false. */
bool tangostd__crypto_totp_code(const char *secret, int64_t unix_sec, char out[7]);

#endif /* TANGOSTD_CRYPTO_INTERNAL_H */
