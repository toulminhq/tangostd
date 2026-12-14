#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#include "../../src/internal/internal.h"
#include "test.h"

/* 내부 헬퍼가 Go 표준 라이브러리와 같은 글자를 내는지 본다(기댓값은 Go 1.2x 실행 결과). */

static void check_v(toulmin_value *v, const char *want) {
    char *s = tangostd__sprint_v(v);
    if (!tangostd_test_str_eq(s, want)) fprintf(stderr, "  %%v got %s want %s\n", s ? s : "(null)", want);
    ASSERT_STR_EQ(s, want);
    free(s);
    toulmin_value_release(v);
}

static void check_json(toulmin_value *v, const char *want) {
    tangostd__buf b = {0};
    toulmin_error *e = tangostd__json_encode(&b, v, NULL);
    ASSERT_NULL(e);
    toulmin_error_free(e);
    if (!tangostd_test_str_eq(b.data, want)) fprintf(stderr, "  json got %s want %s\n", b.data ? b.data : "(null)", want);
    ASSERT_STR_EQ(b.data, want);
    tangostd__buf_free(&b);
    toulmin_value_release(v);
}

static void test_fmt_v(void) {
    /* fmt.Println(1234567.0, 1e20, 123456789.0, 0.0001, 0.00001, 100000.0, 1e21, 3.0, 2.5) */
    double fs[] = {1234567.0, 1e20, 123456789.0, 0.0001, 0.00001, 100000.0, 1e21, 3.0, 2.5};
    const char *want[] = {"1.234567e+06", "1e+20", "1.23456789e+08", "0.0001", "1e-05", "100000", "1e+21", "3", "2.5"};
    for (size_t i = 0; i < sizeof fs / sizeof fs[0]; i++) check_v(toulmin_value_float(fs[i]), want[i]);
    check_v(toulmin_value_time(1500000000), "1970-01-01 00:00:01.5 +0000 UTC");
    check_v(toulmin_value_bytes("ab", 2), "[97 98]");
    toulmin_value *l = toulmin_value_list();
    toulmin_value_list_append(l, toulmin_value_int(1));
    toulmin_value_list_append(l, toulmin_value_string("x"));
    toulmin_value_list_append(l, NULL);
    check_v(l, "[1 x <nil>]");
    toulmin_value *m = toulmin_value_map();
    toulmin_value *xs = toulmin_value_list();
    toulmin_value_list_append(xs, toulmin_value_string("x"));
    toulmin_value_map_set(m, "b", toulmin_value_int(1));
    toulmin_value_map_set(m, "a", xs);
    check_v(m, "map[a:[x] b:1]");
    check_v(toulmin_value_error(toulmin_errorf("e")), "e");
}

static void test_json_encode(void) {
    /* json.Marshal([]any{1234567.0, 1e20, 1e21, 0.000001, 0.0000001, 3.0, "<a&b>", map[string]any{"b": 1, "a": nil}}) */
    toulmin_value *l = toulmin_value_list();
    double fs[] = {1234567.0, 1e20, 1e21, 0.000001, 0.0000001, 3.0};
    for (size_t i = 0; i < sizeof fs / sizeof fs[0]; i++) toulmin_value_list_append(l, toulmin_value_float(fs[i]));
    toulmin_value_list_append(l, toulmin_value_string("<a&b>"));
    toulmin_value *m = toulmin_value_map();
    toulmin_value_map_set(m, "b", toulmin_value_int(1));
    toulmin_value_map_set(m, "a", NULL);
    toulmin_value_list_append(l, m);
    check_json(l, "[1234567,100000000000000000000,1e+21,0.000001,1e-7,3,\"\\u003ca\\u0026b\\u003e\",{\"a\":null,\"b\":1}]");
    check_json(toulmin_value_time(1500000000), "\"1970-01-01T00:00:01.5Z\"");
    check_json(toulmin_value_bytes("ab", 2), "\"YWI=\"");

    tangostd__buf b = {0};
    toulmin_value *zero = toulmin_value_float(0);
    toulmin_error *e = tangostd__json_encode(&b, zero, NULL);
    ASSERT_NULL(e);
    ASSERT_STR_EQ(b.data, "0");
    toulmin_value_release(zero);
    tangostd__buf_free(&b);
    toulmin_value *nan = toulmin_value_float(NAN);
    e = tangostd__json_encode(&b, nan, NULL);
    ASSERT_STR_EQ(toulmin_error_message(e), "json: unsupported value: NaN");
    toulmin_error_free(e);
    toulmin_value_release(nan);
    tangostd__buf_free(&b);
}

static void test_json_decode(void) {
    const char *src = " {\"a\": [1, 2.5, \"x\\u00e9\", true, null], \"b\": {\"c\": -3e2}} ";
    toulmin_value *v = NULL;
    toulmin_error *e = tangostd__json_decode(src, strlen(src), false, &v);
    ASSERT_NULL(e);
    char *s = tangostd__sprint_v(v);
    ASSERT_STR_EQ(s, "map[a:[1 2.5 x\xc3\xa9 true <nil>] b:map[c:-300]]");
    free(s);
    toulmin_value *a = NULL;
    toulmin_value_map_get(v, "a", &a);
    ASSERT_TRUE(toulmin_value_kind_of(toulmin_value_list_at(a, 0)) == TOULMIN_VALUE_FLOAT);
    toulmin_value_release(v);

    e = tangostd__json_decode("{\"n\": 7, \"f\": 7.5}", 18, true, &v);
    ASSERT_NULL(e);
    toulmin_value *n = NULL;
    toulmin_value_map_get(v, "n", &n);
    ASSERT_TRUE(toulmin_value_kind_of(n) == TOULMIN_VALUE_INT && toulmin_value_as_int(n) == 7);
    toulmin_value_map_get(v, "f", &n);
    ASSERT_TRUE(toulmin_value_kind_of(n) == TOULMIN_VALUE_FLOAT);
    toulmin_value_release(v);

    struct { const char *in; const char *msg; } bad[] = {
        {"", "unexpected end of JSON input"},
        {"{", "unexpected end of JSON input"},
        {"x", "invalid character 'x' looking for beginning of value"},
        {"[1,]", "invalid character ']' looking for beginning of value"},
        {"{} x", "invalid character 'x' after top-level value"},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        e = tangostd__json_decode(bad[i].in, strlen(bad[i].in), false, &v);
        ASSERT_STR_EQ(toulmin_error_message(e), bad[i].msg);
        ASSERT_NULL(v);
        toulmin_error_free(e);
    }
}

static void test_base64_time(void) {
    char *s = tangostd__base64_encode("hello?", 6, TANGOSTD__B64_RAW_URL);
    ASSERT_STR_EQ(s, "aGVsbG8_");
    free(s);
    size_t n = 0;
    unsigned char *d = tangostd__base64_decode("aGVsbG8=", 8, TANGOSTD__B64_STD, &n);
    ASSERT_TRUE(d && n == 5 && memcmp(d, "hello", 5) == 0);
    free(d);
    ASSERT_NULL(tangostd__base64_decode("aGVsbG8", 7, TANGOSTD__B64_STD, &n));
    int64_t t = 0;
    ASSERT_TRUE(tangostd__parse_rfc3339("2026-01-02T03:04:05.5+09:00", &t));
    tangostd__buf b = {0};
    tangostd__fmt_rfc3339nano(&b, t);
    ASSERT_STR_EQ(b.data, "2026-01-01T18:04:05.5Z");
    tangostd__buf_free(&b);
    ASSERT_FALSE(tangostd__parse_rfc3339("2026-01-02 03:04:05Z", &t));
}

static void test_verdict(void) {
    toulmin_trace_entry traces[]={{.name="one"},{.name="two"}};
    toulmin_eval_result rows[]={{.verdict=0.8,.trace=traces,.n_trace=1},{.verdict=-0.5,.trace=traces+1,.n_trace=1}};
    const toulmin_trace_entry *out=NULL;
    size_t n=0;
    ASSERT_TRUE(tangostd__minimum(NULL,0)==-1 && tangostd__minimum(rows,2)==-0.5);
    ASSERT_TRUE(tangostd__merge_trace(rows,2,&out,&n) && n==2);
    ASSERT_STR_EQ(out[0].name,"one");
    ASSERT_STR_EQ(out[1].name,"two");
    free((void *)out);
}

void run_tests(void) {
    test_verdict();
    test_fmt_v();
    test_json_encode();
    test_json_decode();
    test_base64_time();
}
