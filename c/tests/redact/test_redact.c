#define _POSIX_C_SOURCE 200809L
#include <tangstd/redact.h>

#include "test.h"

/* fn(nil, slog.String(key, val)).Value.String() 대응 */
static bool replaced_is(const char *const *keys, size_t n, const char *key, const char *val, const char *want) {
    tangine_value *v = tangine_value_string(val);
    tangine_value *got = tangstd_redact_replace_attr(keys, n, key, v);
    const char *s = tangine_value_as_string(got, NULL);
    bool ok = s && strcmp(s, want) == 0;
    if (!ok) fprintf(stderr, "key %s: got %s; want %s\n", key, s ? s : "(null)", want);
    tangine_value_release(got);
    tangine_value_release(v);
    return ok;
}

#define DK tangstd_redact_default_keys, tangstd_redact_default_keys_n

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_redact_funcs, "src/redact");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

/* TestDefaultKeysKebab */
static void test_default_keys_kebab(void) {
    const char *masked[] = {"refresh-token", "Access-Token", "password-hash", "secret-enc", "id-token",
                            "id_token",      "client_secret", "Cookie",       "Set-Cookie", "private-key"};
    const char *kept[] = {"user-id", "email", "op"};
    for (size_t i = 0; i < sizeof masked / sizeof masked[0]; i++)
        TANGSTD_CHECK(replaced_is(DK, masked[i], "v", tangstd_redact_redacted), masked[i]);
    for (size_t i = 0; i < sizeof kept / sizeof kept[0]; i++) TANGSTD_CHECK(replaced_is(DK, kept[i], "v", "v"), kept[i]);
}

/* TestReplaceAttrCustomKey */
static void test_replace_attr_custom_key(void) {
    const char *keys[] = {"national_id"};
    ASSERT_TRUE(replaced_is(keys, 1, "national_id", "123-45-6789", tangstd_redact_redacted));
    ASSERT_TRUE(replaced_is(keys, 1, "password", "x", "x"));
}

/* TestReplaceAttrPreservesNonSensitive */
static void test_replace_attr_preserves_non_sensitive(void) { ASSERT_TRUE(replaced_is(DK, "op", "Login", "Login")); }

/* TestReplaceAttrMasksSensitiveKey */
static void test_replace_attr_masks_sensitive_key(void) {
    ASSERT_TRUE(replaced_is(DK, "password", "plaintext", tangstd_redact_redacted));
}

/* TestReplaceAttrMasksUppercaseKey */
static void test_replace_attr_masks_uppercase_key(void) {
    ASSERT_TRUE(replaced_is(DK, "Authorization", "Bearer xxx", tangstd_redact_redacted));
}

void run_tests(void) {
    test_funcs();
    test_default_keys_kebab();
    test_replace_attr_custom_key();
    test_replace_attr_preserves_non_sensitive();
    test_replace_attr_masks_sensitive_key();
    test_replace_attr_masks_uppercase_key();
}
