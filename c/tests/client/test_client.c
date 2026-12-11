#define _POSIX_C_SOURCE 200809L
#include <tangostd/client.h>

#include <stdlib.h>
#include <string.h>

#include "../../src/client/client_internal.h"
#include "test.h"

/* uaSamples: 실제 User-Agent와 기대하는 브라우저·OS·기기 종류 */
static const struct { const char *ua, *browser, *os, *device; } ua_samples[] = {
    {"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "Windows", "desktop"},
    {"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 Edg/131.0.0.0", "Edge", "Windows", "desktop"},
    {"Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Safari/605.1.15", "Safari", "macOS", "desktop"},
    {"Mozilla/5.0 (X11; Linux x86_64; rv:133.0) Gecko/20100101 Firefox/133.0", "Firefox", "Linux", "desktop"},
    {"Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Mobile/15E148 Safari/604.1", "Safari", "iOS", "mobile"},
    {"Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) CriOS/131.0.6778.73 Mobile/15E148 Safari/604.1", "Chrome", "iOS", "mobile"},
    {"Mozilla/5.0 (iPad; CPU OS 17_0 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/17.0 Mobile/15E148 Safari/604.1", "Safari", "iOS", "tablet"},
    {"Mozilla/5.0 (Linux; Android 14; SM-S928N) AppleWebKit/537.36 (KHTML, like Gecko) SamsungBrowser/26.0 Chrome/122.0.0.0 Mobile Safari/537.36", "Samsung Internet", "Android", "mobile"},
    {"Mozilla/5.0 (Linux; Android 13; SM-X710) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "Android", "tablet"},
    {"Mozilla/5.0 (X11; CrOS x86_64 14541.0.0) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "ChromeOS", "desktop"},
    {"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 OPR/115.0.0.0", "Opera", "Windows", "desktop"},
    {"hurl/6.0.0", "Hurl", "", ""},
    {"curl/8.5.0", "curl", "", ""},
    {"", "", "", ""},
    {"something-unknown", "", "", ""},
};
#define N_SAMPLES (sizeof ua_samples / sizeof ua_samples[0])

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_client_funcs, "src/client");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

/* TestBrowserOf */
static void test_browser_of(void) {
    for (size_t i = 0; i < N_SAMPLES; i++) ASSERT_STR_EQ(tangostd__client_browser_of(ua_samples[i].ua), ua_samples[i].browser);
}

/* TestOsOf */
static void test_os_of(void) {
    for (size_t i = 0; i < N_SAMPLES; i++) ASSERT_STR_EQ(tangostd__client_os_of(ua_samples[i].ua), ua_samples[i].os);
}

/* TestDeviceOf */
static void test_device_of(void) {
    for (size_t i = 0; i < N_SAMPLES; i++)
        ASSERT_STR_EQ(tangostd__client_device_of(ua_samples[i].ua, ua_samples[i].os), ua_samples[i].device);
}

/* TestTruncateUTF8 */
static void test_truncate_utf8(void) {
    ASSERT_TRUE(tangostd__client_truncate_utf8("abc", 3, 5) == 3);
    ASSERT_TRUE(tangostd__client_truncate_utf8("abcdef", 6, 3) == 3);
    char long_s[901];
    for (size_t i = 0; i < 300; i++) memcpy(long_s + 3 * i, "가", 3); /* 900바이트, 글자당 3바이트 */
    long_s[900] = '\0';
    ASSERT_TRUE(tangostd__client_truncate_utf8(long_s, 900, 512) == 510);
}

static const char *map_str(toulmin_value *m, const char *key) {
    toulmin_value *v = NULL;
    return toulmin_value_map_get(m, key, &v) ? toulmin_value_as_string(v, NULL) : NULL;
}

/* TestDescribe */
static void test_describe(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    char ip[61];
    memset(ip, '1', 60);
    ip[60] = '\0';
    char ua[512];
    snprintf(ua, sizeof ua, "  %s ", ua_samples[4].ua);
    toulmin_value *client = toulmin_value_map();
    toulmin_value_map_set(client, "ip", toulmin_value_string(ip));
    toulmin_value_map_set(client, "user-agent", toulmin_value_string(ua));
    ctx->set(ctx, "client", client);

    const char *out_path[] = {"session", "client"};
    const char *ip_path[] = {"client", "ip"};
    const char *ua_path[] = {"client", "user-agent"};
    toulmin_spec *out = toulmin_out_spec("info", out_path, 2);
    toulmin_spec *specs[3] = {toulmin_in_spec_path("ip", ip_path, 2), toulmin_in_spec_path("user-agent", ua_path, 2), out};
    toulmin_error *err = tangostd_client_describe(ctx, specs, 3, NULL);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    toulmin_value *s = ctx->get(ctx, "session"), *info = NULL;
    ASSERT_TRUE(s && toulmin_value_map_get(s, "client", &info) && info);
    const char *got_ip = map_str(info, "ip");
    ASSERT_TRUE(got_ip && strlen(got_ip) == 45);
    ASSERT_STR_EQ(map_str(info, "user-agent"), ua_samples[4].ua);
    ASSERT_STR_EQ(map_str(info, "browser"), "Safari");
    ASSERT_STR_EQ(map_str(info, "os"), "iOS");
    ASSERT_STR_EQ(map_str(info, "device-type"), "mobile");

    err = tangostd_client_describe(ctx, &out, 1, NULL);
    ASSERT_NULL(err);
    toulmin_error_free(err);
    s = ctx->get(ctx, "session");
    info = NULL;
    ASSERT_TRUE(s && toulmin_value_map_get(s, "client", &info) && info);
    ASSERT_STR_EQ(map_str(info, "ip"), "");
    ASSERT_STR_EQ(map_str(info, "browser"), "");
    ASSERT_STR_EQ(map_str(info, "device-type"), "");

    toulmin_spec *bad_ip = toulmin_in_spec_value("ip", toulmin_value_int(1));
    err = tangostd_client_describe(ctx, &bad_ip, 1, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);
    toulmin_spec *bad_ua = toulmin_in_spec_value("user-agent", toulmin_value_int(1));
    err = tangostd_client_describe(ctx, &bad_ua, 1, NULL);
    ASSERT_NOT_NULL(err);
    toulmin_error_free(err);

    toulmin_spec_free(bad_ip);
    toulmin_spec_free(bad_ua);
    for (size_t i = 0; i < 3; i++) toulmin_spec_free(specs[i]);
    toulmin_map_context_destroy(ctx);
}

void run_tests(void) {
    test_funcs();
    test_browser_of();
    test_os_of();
    test_device_of();
    test_truncate_utf8();
    test_describe();
}
