#define _POSIX_C_SOURCE 200809L
#include "auth_internal.h"
#include "../internal/internal.h"

#include <stdlib.h>
#include <string.h>

/* 문자열 출력(s는 차용). s == NULL이면 메모리 부족. */
static toulmin_error *set_str(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, const char *s) {
    if (!s) return toulmin_errorf("out of memory");
    return toulmin_specs_set(ctx, specs, n, name, toulmin_value_string(s));
}

/* NewOpaqueToken — do: 32바이트 난수 hex 불투명 토큰(token)과 그 SHA-256 hex(hash)를 낸다 */
toulmin_error *tangostd_auth_new_opaque_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    unsigned char b[32];
    tangostd__auth_rand_bytes(b, sizeof b);
    char *token = tangostd__hex_encode(b, sizeof b);
    char *hash = token ? tangostd__auth_sha256_hex(token, strlen(token)) : NULL;
    toulmin_error *e = set_str(ctx, specs, n_specs, "token", token);
    if (!e) e = set_str(ctx, specs, n_specs, "hash", hash);
    free(token);
    free(hash);
    return e;
}

/* GenerateResetToken — do: NewOpaqueToken과 같다 (ssac @func generateResetToken 이름 유지) */
toulmin_error *tangostd_auth_generate_reset_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    return tangostd_auth_new_opaque_token(ctx, specs, n_specs, user_data);
}

/* HashRefreshToken — do: refresh token의 sha256 hex를 hash로 낸다 */
toulmin_error *tangostd_auth_hash_refresh_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *token = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "token", &token);
    if (e) return e;
    char *h = tangostd__auth_refresh_token_hash(token);
    free(token);
    e = set_str(ctx, specs, n_specs, "hash", h);
    free(h);
    return e;
}

/* IssueToken / RefreshToken 공용: claims로 서명해 token_name·expires-at(·hash)을 낸다 */
static toulmin_error *issue(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, bool refresh) {
    toulmin_value *claims = NULL;
    (void)toulmin_specs_get(ctx, specs, n_specs, "claims", &claims);
    tangostd__auth_config cfg;
    tangostd__auth_current_config(&cfg);
    char *token = NULL;
    int64_t exp = 0;
    toulmin_error *e = tangostd__auth_sign_token(&cfg, refresh ? cfg.refresh_ttl : cfg.access_ttl,
                                                 refresh ? "RefreshTTL" : "AccessTTL", claims, &token, &exp);
    tangostd__auth_config_free(&cfg);
    toulmin_value_release(claims);
    if (e) return e;
    e = set_str(ctx, specs, n_specs, refresh ? "refresh-token" : "access-token", token);
    if (!e) e = toulmin_specs_set(ctx, specs, n_specs, "expires-at", toulmin_value_time(exp));
    if (!e && refresh) {
        char *h = tangostd__auth_refresh_token_hash(token);
        e = set_str(ctx, specs, n_specs, "hash", h);
        free(h);
    }
    free(token);
    return e;
}

/* IssueToken — do: claims로 HS256 액세스 토큰을 서명해 access-token·expires-at으로 낸다 */
toulmin_error *tangostd_auth_issue_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    return issue(ctx, specs, n_specs, false);
}

/* RefreshToken — do: claims로 HS256 리프레시 토큰을 서명해 refresh-token·expires-at·hash로 낸다 */
toulmin_error *tangostd_auth_refresh_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    return issue(ctx, specs, n_specs, true);
}

/* claims["typ"] == "refresh" */
static bool is_refresh(const toulmin_value *claims) {
    toulmin_value *v = NULL;
    if (!toulmin_value_map_get(claims, "typ", &v)) return false;
    size_t n = 0;
    const char *s = toulmin_value_as_string(v, &n);
    return s && n == strlen(TANGOSTD__AUTH_REFRESH_TYP) && memcmp(s, TANGOSTD__AUTH_REFRESH_TYP, n) == 0;
}

/* VerifyToken — do: HS256 JWT를 검증하고 claim 집합을 claims로 낸다 (실패 시 멈춤) */
toulmin_error *tangostd_auth_verify_token(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *token = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "token", &token);
    if (e) return e;
    toulmin_value *claims = NULL;
    e = tangostd__auth_parse_token(token, &claims);
    free(token);
    if (e) return e;
    if (is_refresh(claims)) {
        toulmin_value_release(claims);
        return toulmin_errorf("auth: refresh token used as access token");
    }
    return toulmin_specs_set(ctx, specs, n_specs, "claims", claims);
}

/* RefreshRotate — do: refresh token을 검증하고 같은 claims로 새 access·refresh 토큰을 서명한다 */
toulmin_error *tangostd_auth_refresh_rotate(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    char *old = NULL;
    toulmin_error *e = tangostd__arg_string(ctx, specs, n_specs, "refresh-token", &old);
    if (e) return e;
    toulmin_value *parsed = NULL;
    e = tangostd__auth_parse_token(old, &parsed);
    if (e) { free(old); return toulmin_error_wrap(e, "auth: verify refresh token"); }
    if (!is_refresh(parsed)) {
        toulmin_value_release(parsed);
        free(old);
        return toulmin_errorf("auth: access token used as refresh token");
    }
    /* exp·jti·typ를 뺀 사본 */
    toulmin_value *claims = toulmin_value_map();
    bool ok = claims != NULL;
    for (size_t i = 0; ok && i < toulmin_value_len(parsed); i++) {
        const char *k = toulmin_value_map_key_at(parsed, i);
        if (strcmp(k, "exp") == 0 || strcmp(k, "jti") == 0 || strcmp(k, "typ") == 0) continue;
        ok = toulmin_value_map_set(claims, k, toulmin_value_retain(toulmin_value_map_value_at(parsed, i))) == TOULMIN_OK;
    }
    toulmin_value_release(parsed);
    if (!ok) { toulmin_value_release(claims); free(old); return toulmin_errorf("out of memory"); }

    tangostd__auth_config cfg;
    tangostd__auth_current_config(&cfg);
    char *access = NULL, *refresh = NULL;
    int64_t exp = 0, unused = 0;
    e = tangostd__auth_sign_token(&cfg, cfg.access_ttl, "AccessTTL", claims, &access, &unused);
    if (e) e = toulmin_error_wrap(e, "auth: issue access token");
    if (!e) {
        e = tangostd__auth_sign_token(&cfg, cfg.refresh_ttl, "RefreshTTL", claims, &refresh, &exp);
        if (e) e = toulmin_error_wrap(e, "auth: issue refresh token");
    }
    tangostd__auth_config_free(&cfg);

    if (!e) e = toulmin_specs_set(ctx, specs, n_specs, "claims", toulmin_value_retain(claims));
    if (!e) {
        char *h = tangostd__auth_refresh_token_hash(old);
        e = set_str(ctx, specs, n_specs, "old-hash", h);
        free(h);
    }
    if (!e) e = set_str(ctx, specs, n_specs, "access-token", access);
    if (!e) e = set_str(ctx, specs, n_specs, "refresh-token", refresh);
    if (!e) {
        char *h = tangostd__auth_refresh_token_hash(refresh);
        e = set_str(ctx, specs, n_specs, "refresh-hash", h);
        free(h);
    }
    if (!e) e = toulmin_specs_set(ctx, specs, n_specs, "expires-at", toulmin_value_time(exp));
    toulmin_value_release(claims);
    free(old);
    free(access);
    free(refresh);
    return e;
}
