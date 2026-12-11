#define _POSIX_C_SOURCE 200809L
#include <tangostd/crypto.h>

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"
#include "crypto_internal.h"

/* net/url의 escape: keep에 있거나 영숫자면 그대로, 나머지는 %XX(대문자). */
static void url_escape(tangostd__buf *b, const char *s, const char *keep) {
    static const char hex[] = "0123456789ABCDEF";
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned char c = *p;
        bool alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
        if (alnum || (c && strchr(keep, c))) {
            tangostd__buf_putc(b, (char)c);
        } else {
            tangostd__buf_putc(b, '%');
            tangostd__buf_putc(b, hex[c >> 4]);
            tangostd__buf_putc(b, hex[c & 15]);
        }
    }
}

#define PATH_KEEP    "$&+,-./:;=@_~" /* url.URL.EscapedPath (encodePath) */
#define SEGMENT_KEEP "$&+-.:=@_~"    /* url.PathEscape (encodePathSegment) */

toulmin_error *tangostd_crypto_generate_otp(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *issuer;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "issuer", &issuer);
    if (err) return err;
    char *account;
    err = tangostd__arg_string(ctx, specs, n_specs, "account-name", &account);
    if (err) { free(issuer); return err; }
    /* totp.Generate(GenerateOpts{Issuer, AccountName}): Period 30, SecretSize 20, Digits 6, SHA1 */
    if (issuer[0] == '\0') err = toulmin_errorf("Issuer must be set");
    else if (account[0] == '\0') err = toulmin_errorf("AccountName must be set");
    unsigned char raw[20];
    if (!err) err = tangostd__crypto_rand(raw, sizeof raw);
    char *secret = err ? NULL : tangostd__crypto_base32_encode(raw, sizeof raw);
    if (!err && !secret) err = toulmin_errorf("out of memory");
    if (err) { free(issuer); free(account); return err; }

    /* url.URL{Scheme: "otpauth", Host: "totp", Path: "/" + issuer + ":" + account, RawQuery: EncodeQuery(v)} */
    tangostd__buf u = {0};
    tangostd__buf_puts(&u, "otpauth://totp/");
    url_escape(&u, issuer, PATH_KEEP);
    tangostd__buf_putc(&u, ':');
    url_escape(&u, account, PATH_KEEP);
    tangostd__buf_puts(&u, "?algorithm=SHA1&digits=6&issuer=");
    url_escape(&u, issuer, SEGMENT_KEEP);
    tangostd__buf_puts(&u, "&period=30&secret=");
    tangostd__buf_puts(&u, secret);
    free(issuer);
    free(account);
    char *url = tangostd__buf_take(&u);
    if (!url) { free(secret); return toulmin_errorf("out of memory"); }

    err = toulmin_specs_set(ctx, specs, n_specs, "secret", toulmin_value_string(secret));
    free(secret);
    if (!err) err = toulmin_specs_set(ctx, specs, n_specs, "url", toulmin_value_string(url));
    free(url);
    return err;
}
