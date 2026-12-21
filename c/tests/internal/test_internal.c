#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#include "../../src/internal/internal.h"
#include "test.h"

/* 내부 헬퍼가 Go 표준 라이브러리와 같은 글자를 내는지 본다(기댓값은 Go 1.2x 실행 결과). */

static void check_v(tangine_value *v, const char *want) {
    char *s = tangstd__sprint_v(v);
    if (!tangstd_test_str_eq(s, want)) fprintf(stderr, "  %%v got %s want %s\n", s ? s : "(null)", want);
    ASSERT_STR_EQ(s, want);
    free(s);
    tangine_value_release(v);
}

static void check_json(tangine_value *v, const char *want) {
    tangstd__buf b = {0};
    tangine_error *e = tangstd__json_encode(&b, v, NULL);
    ASSERT_NULL(e);
    tangine_error_free(e);
    if (!tangstd_test_str_eq(b.data, want)) fprintf(stderr, "  json got %s want %s\n", b.data ? b.data : "(null)", want);
    ASSERT_STR_EQ(b.data, want);
    tangstd__buf_free(&b);
    tangine_value_release(v);
}

static void test_fmt_v(void) {
    /* fmt.Println(1234567.0, 1e20, 123456789.0, 0.0001, 0.00001, 100000.0, 1e21, 3.0, 2.5) */
    double fs[] = {1234567.0, 1e20, 123456789.0, 0.0001, 0.00001, 100000.0, 1e21, 3.0, 2.5};
    const char *want[] = {"1.234567e+06", "1e+20", "1.23456789e+08", "0.0001", "1e-05", "100000", "1e+21", "3", "2.5"};
    for (size_t i = 0; i < sizeof fs / sizeof fs[0]; i++) check_v(tangine_value_float(fs[i]), want[i]);
    check_v(tangine_value_time(1500000000), "1970-01-01 00:00:01.5 +0000 UTC");
    check_v(tangine_value_bytes("ab", 2), "[97 98]");
    tangine_value *l = tangine_value_list();
    tangine_value_list_append(l, tangine_value_int(1));
    tangine_value_list_append(l, tangine_value_string("x"));
    tangine_value_list_append(l, NULL);
    check_v(l, "[1 x <nil>]");
    tangine_value *m = tangine_value_map();
    tangine_value *xs = tangine_value_list();
    tangine_value_list_append(xs, tangine_value_string("x"));
    tangine_value_map_set(m, "b", tangine_value_int(1));
    tangine_value_map_set(m, "a", xs);
    check_v(m, "map[a:[x] b:1]");
    check_v(tangine_value_error(tangine_errorf("e")), "e");
}

static void test_json_encode(void) {
    /* json.Marshal([]any{1234567.0, 1e20, 1e21, 0.000001, 0.0000001, 3.0, "<a&b>", map[string]any{"b": 1, "a": nil}}) */
    tangine_value *l = tangine_value_list();
    double fs[] = {1234567.0, 1e20, 1e21, 0.000001, 0.0000001, 3.0};
    for (size_t i = 0; i < sizeof fs / sizeof fs[0]; i++) tangine_value_list_append(l, tangine_value_float(fs[i]));
    tangine_value_list_append(l, tangine_value_string("<a&b>"));
    tangine_value *m = tangine_value_map();
    tangine_value_map_set(m, "b", tangine_value_int(1));
    tangine_value_map_set(m, "a", NULL);
    tangine_value_list_append(l, m);
    check_json(l, "[1234567,100000000000000000000,1e+21,0.000001,1e-7,3,\"\\u003ca\\u0026b\\u003e\",{\"a\":null,\"b\":1}]");
    check_json(tangine_value_time(1500000000), "\"1970-01-01T00:00:01.5Z\"");
    check_json(tangine_value_bytes("ab", 2), "\"YWI=\"");

    tangstd__buf b = {0};
    tangine_value *zero = tangine_value_float(0);
    tangine_error *e = tangstd__json_encode(&b, zero, NULL);
    ASSERT_NULL(e);
    ASSERT_STR_EQ(b.data, "0");
    tangine_value_release(zero);
    tangstd__buf_free(&b);
    tangine_value *nan = tangine_value_float(NAN);
    e = tangstd__json_encode(&b, nan, NULL);
    ASSERT_STR_EQ(tangine_error_message(e), "json: unsupported value: NaN");
    tangine_error_free(e);
    tangine_value_release(nan);
    tangstd__buf_free(&b);
}

static void test_json_decode(void) {
    const char *src = " {\"a\": [1, 2.5, \"x\\u00e9\", true, null], \"b\": {\"c\": -3e2}} ";
    tangine_value *v = NULL;
    tangine_error *e = tangstd__json_decode(src, strlen(src), false, &v);
    ASSERT_NULL(e);
    char *s = tangstd__sprint_v(v);
    ASSERT_STR_EQ(s, "map[a:[1 2.5 x\xc3\xa9 true <nil>] b:map[c:-300]]");
    free(s);
    tangine_value *a = NULL;
    tangine_value_map_get(v, "a", &a);
    ASSERT_TRUE(tangine_value_kind_of(tangine_value_list_at(a, 0)) == TANGINE_VALUE_FLOAT);
    tangine_value_release(v);

    e = tangstd__json_decode("{\"n\": 7, \"f\": 7.5}", 18, true, &v);
    ASSERT_NULL(e);
    tangine_value *n = NULL;
    tangine_value_map_get(v, "n", &n);
    ASSERT_TRUE(tangine_value_kind_of(n) == TANGINE_VALUE_INT && tangine_value_as_int(n) == 7);
    tangine_value_map_get(v, "f", &n);
    ASSERT_TRUE(tangine_value_kind_of(n) == TANGINE_VALUE_FLOAT);
    tangine_value_release(v);

    struct { const char *in; const char *msg; } bad[] = {
        {"", "unexpected end of JSON input"},
        {"{", "unexpected end of JSON input"},
        {"x", "invalid character 'x' looking for beginning of value"},
        {"[1,]", "invalid character ']' looking for beginning of value"},
        {"{} x", "invalid character 'x' after top-level value"},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        e = tangstd__json_decode(bad[i].in, strlen(bad[i].in), false, &v);
        ASSERT_STR_EQ(tangine_error_message(e), bad[i].msg);
        ASSERT_NULL(v);
        tangine_error_free(e);
    }
}

static void test_base64_time(void) {
    char *s = tangstd__base64_encode("hello?", 6, TANGSTD__B64_RAW_URL);
    ASSERT_STR_EQ(s, "aGVsbG8_");
    free(s);
    size_t n = 0;
    unsigned char *d = tangstd__base64_decode("aGVsbG8=", 8, TANGSTD__B64_STD, &n);
    ASSERT_TRUE(d && n == 5 && memcmp(d, "hello", 5) == 0);
    free(d);
    ASSERT_NULL(tangstd__base64_decode("aGVsbG8", 7, TANGSTD__B64_STD, &n));
    int64_t t = 0;
    ASSERT_TRUE(tangstd__parse_rfc3339("2026-01-02T03:04:05.5+09:00", &t));
    tangstd__buf b = {0};
    tangstd__fmt_rfc3339nano(&b, t);
    ASSERT_STR_EQ(b.data, "2026-01-01T18:04:05.5Z");
    tangstd__buf_free(&b);
    ASSERT_FALSE(tangstd__parse_rfc3339("2026-01-02 03:04:05Z", &t));
}

void run_tests(void) {
    test_fmt_v();
    test_json_encode();
    test_json_decode();
    test_base64_time();
}
