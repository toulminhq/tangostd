#define _POSIX_C_SOURCE 200809L
#include <tangstd/crypto.h>

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"
#include "crypto_internal.h"

/* net/url의 escape: keep에 있거나 영숫자면 그대로, 나머지는 %XX(대문자). */
static void url_escape(tangstd__buf *b, const char *s, const char *keep) {
    static const char hex[] = "0123456789ABCDEF";
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned char c = *p;
        bool alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
        if (alnum || (c && strchr(keep, c))) {
            tangstd__buf_putc(b, (char)c);
        } else {
            tangstd__buf_putc(b, '%');
            tangstd__buf_putc(b, hex[c >> 4]);
            tangstd__buf_putc(b, hex[c & 15]);
        }
    }
}

#define PATH_KEEP    "$&+,-./:;=@_~" /* url.URL.EscapedPath (encodePath) */
#define SEGMENT_KEEP "$&+-.:=@_~"    /* url.PathEscape (encodePathSegment) */

tangine_error *tangstd_crypto_generate_otp(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *issuer;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "issuer", &issuer);
    if (err) return err;
    char *account;
    err = tangstd__arg_string(ctx, specs, n_specs, "account-name", &account);
    if (err) { free(issuer); return err; }
    /* totp.Generate(GenerateOpts{Issuer, AccountName}): Period 30, SecretSize 20, Digits 6, SHA1 */
    if (issuer[0] == '\0') err = tangine_errorf("Issuer must be set");
    else if (account[0] == '\0') err = tangine_errorf("AccountName must be set");
    unsigned char raw[20];
    if (!err) err = tangstd__crypto_rand(raw, sizeof raw);
    char *secret = err ? NULL : tangstd__crypto_base32_encode(raw, sizeof raw);
    if (!err && !secret) err = tangine_errorf("out of memory");
    if (err) { free(issuer); free(account); return err; }

    /* url.URL{Scheme: "otpauth", Host: "totp", Path: "/" + issuer + ":" + account, RawQuery: EncodeQuery(v)} */
    tangstd__buf u = {0};
    tangstd__buf_puts(&u, "otpauth://totp/");
    url_escape(&u, issuer, PATH_KEEP);
    tangstd__buf_putc(&u, ':');
    url_escape(&u, account, PATH_KEEP);
    tangstd__buf_puts(&u, "?algorithm=SHA1&digits=6&issuer=");
    url_escape(&u, issuer, SEGMENT_KEEP);
    tangstd__buf_puts(&u, "&period=30&secret=");
    tangstd__buf_puts(&u, secret);
    free(issuer);
    free(account);
    char *url = tangstd__buf_take(&u);
    if (!url) { free(secret); return tangine_errorf("out of memory"); }

    err = tangine_specs_set(ctx, specs, n_specs, "secret", tangine_value_string(secret));
    free(secret);
    if (!err) err = tangine_specs_set(ctx, specs, n_specs, "url", tangine_value_string(url));
    free(url);
    return err;
}
