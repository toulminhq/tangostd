#define _POSIX_C_SOURCE 200809L
#include <tangstd/text.h>

#include <string.h>

#include "test.h"

/* TestFuncs */
static void test_funcs(void) {
    tangine_error *e = tangine_registry_check(&tangstd_text_funcs, "src/text");
    if (e) fprintf(stderr, "%s\n", tangine_error_message(e));
    ASSERT_NULL(e);
    tangine_error_free(e);
}

static tangine_context *new_ctx(void) {
    tangine_context *ctx = tangine_map_context_create();
    tangine_map_context_set_value_destructor(ctx, tangine_value_release);
    return ctx;
}

/* TestTruncateText */
static void test_truncate_text(void) {
    const char *out_path[] = {"t"};
    tangine_spec *out = tangine_out_spec("truncated", out_path, 1);
    struct { const char *text; int64_t max; const char *suffix; const char *want; } ok[] = {
        {"긴 문장입니다", 3, NULL, "긴 문..."},
        {"긴 문장입니다", 3, "…", "긴 문…"},
        {"짧다", 5, NULL, "짧다"},
        {"abc", 0, "", "..."},                 /* 빈 suffix는 기본값 */
        {"a\xFF" "bc", 2, "!", "a\xEF\xBF\xBD!"}, /* 틀린 바이트는 rune 하나, 잘리면 U+FFFD (Go와 같음) */
        {"a\xFF", 2, NULL, "a\xFF"},           /* 자르지 않으면 그대로 */
    };
    for (size_t i = 0; i < sizeof ok / sizeof ok[0]; i++) {
        tangine_context *ctx = new_ctx();
        tangine_spec *s[4] = {tangine_in_spec_value("text", tangine_value_string(ok[i].text)),
                              tangine_in_spec_value("max-length", tangine_value_int(ok[i].max)), out, NULL};
        size_t n = 3;
        if (ok[i].suffix) s[n++] = tangine_in_spec_value("suffix", tangine_value_string(ok[i].suffix));
        tangine_error *err = tangstd_text_truncate_text(ctx, s, n, NULL);
        ASSERT_NULL(err);
        tangine_error_free(err);
        tangine_value *got = ctx->get(ctx, "t");
        ASSERT_STR_EQ(got ? tangine_value_as_string(got, NULL) : NULL, ok[i].want);
        tangine_spec_free(s[0]);
        tangine_spec_free(s[1]);
        if (n == 4) tangine_spec_free(s[3]);
        tangine_map_context_destroy(ctx);
    }

    tangine_spec *text = tangine_in_spec_value("text", tangine_value_string("abc"));
    tangine_spec *max = tangine_in_spec_value("max-length", tangine_value_int(1));
    tangine_spec *neg = tangine_in_spec_value("max-length", tangine_value_int(-1));
    tangine_spec *bad_suffix = tangine_in_spec_value("suffix", tangine_value_int(1));
    struct { tangine_spec *s[3]; size_t n; } bad[] = {
        {{NULL}, 0},
        {{text}, 1},
        {{text, neg}, 2},
        {{text, max, bad_suffix}, 3},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        tangine_context *ctx = new_ctx();
        tangine_error *err = tangstd_text_truncate_text(ctx, bad[i].s, bad[i].n, NULL);
        if (!err) fprintf(stderr, "  case %zu: want error\n", i);
        ASSERT_NOT_NULL(err);
        if (i == 2) ASSERT_STR_EQ(tangine_error_message(err), "text: max-length must not be negative, got -1");
        tangine_error_free(err);
        tangine_map_context_destroy(ctx);
    }
    tangine_spec_free(text);
    tangine_spec_free(max);
    tangine_spec_free(neg);
    tangine_spec_free(bad_suffix);
    tangine_spec_free(out);
}

static void test_transforms(void) {
    tangine_context *c=new_ctx();
    const char *path[]={"out"};
    tangine_spec *a[]={
        tangine_in_spec_value("text",tangine_value_string("Hello World!")),
        tangine_out_spec("slug",path,1),
        tangine_in_spec_value("html",tangine_value_string("<p onclick='x()'>hi</p><script>evil()</script>")),
        tangine_out_spec("sanitized",path,1)
    };
    ASSERT_NULL(tangstd_text_generate_slug(c,a,2,NULL));
    ASSERT_STR_EQ(tangine_value_as_string(c->get(c,"out"),NULL),"hello-world");
    ASSERT_NULL(tangstd_text_sanitize_html(c,a+2,2,NULL));
    ASSERT_STR_EQ(tangine_value_as_string(c->get(c,"out"),NULL),"<p>hi</p>");
    for (int i=0;i<4;i++) tangine_spec_free(a[i]);
    tangine_map_context_destroy(c);
}

void run_tests(void) {
    test_transforms();
    test_funcs();
    test_truncate_text();
}
