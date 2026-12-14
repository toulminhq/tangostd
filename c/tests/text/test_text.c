#define _POSIX_C_SOURCE 200809L
#include <tangostd/text.h>

#include <string.h>

#include "test.h"

/* TestFuncs */
static void test_funcs(void) {
    toulmin_error *e = toulmin_registry_check(&tangostd_text_funcs, "src/text");
    if (e) fprintf(stderr, "%s\n", toulmin_error_message(e));
    ASSERT_NULL(e);
    toulmin_error_free(e);
}

static toulmin_context *new_ctx(void) {
    toulmin_context *ctx = toulmin_map_context_create();
    toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
    return ctx;
}

/* TestTruncateText */
static void test_truncate_text(void) {
    const char *out_path[] = {"t"};
    toulmin_spec *out = toulmin_out_spec("truncated", out_path, 1);
    struct { const char *text; int64_t max; const char *suffix; const char *want; } ok[] = {
        {"긴 문장입니다", 3, NULL, "긴 문..."},
        {"긴 문장입니다", 3, "…", "긴 문…"},
        {"짧다", 5, NULL, "짧다"},
        {"abc", 0, "", "..."},                 /* 빈 suffix는 기본값 */
        {"a\xFF" "bc", 2, "!", "a\xEF\xBF\xBD!"}, /* 틀린 바이트는 rune 하나, 잘리면 U+FFFD (Go와 같음) */
        {"a\xFF", 2, NULL, "a\xFF"},           /* 자르지 않으면 그대로 */
    };
    for (size_t i = 0; i < sizeof ok / sizeof ok[0]; i++) {
        toulmin_context *ctx = new_ctx();
        toulmin_spec *s[4] = {toulmin_in_spec_value("text", toulmin_value_string(ok[i].text)),
                              toulmin_in_spec_value("max-length", toulmin_value_int(ok[i].max)), out, NULL};
        size_t n = 3;
        if (ok[i].suffix) s[n++] = toulmin_in_spec_value("suffix", toulmin_value_string(ok[i].suffix));
        toulmin_error *err = tangostd_text_truncate_text(ctx, s, n, NULL);
        ASSERT_NULL(err);
        toulmin_error_free(err);
        toulmin_value *got = ctx->get(ctx, "t");
        ASSERT_STR_EQ(got ? toulmin_value_as_string(got, NULL) : NULL, ok[i].want);
        toulmin_spec_free(s[0]);
        toulmin_spec_free(s[1]);
        if (n == 4) toulmin_spec_free(s[3]);
        toulmin_map_context_destroy(ctx);
    }

    toulmin_spec *text = toulmin_in_spec_value("text", toulmin_value_string("abc"));
    toulmin_spec *max = toulmin_in_spec_value("max-length", toulmin_value_int(1));
    toulmin_spec *neg = toulmin_in_spec_value("max-length", toulmin_value_int(-1));
    toulmin_spec *bad_suffix = toulmin_in_spec_value("suffix", toulmin_value_int(1));
    struct { toulmin_spec *s[3]; size_t n; } bad[] = {
        {{NULL}, 0},
        {{text}, 1},
        {{text, neg}, 2},
        {{text, max, bad_suffix}, 3},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        toulmin_context *ctx = new_ctx();
        toulmin_error *err = tangostd_text_truncate_text(ctx, bad[i].s, bad[i].n, NULL);
        if (!err) fprintf(stderr, "  case %zu: want error\n", i);
        ASSERT_NOT_NULL(err);
        if (i == 2) ASSERT_STR_EQ(toulmin_error_message(err), "text: max-length must not be negative, got -1");
        toulmin_error_free(err);
        toulmin_map_context_destroy(ctx);
    }
    toulmin_spec_free(text);
    toulmin_spec_free(max);
    toulmin_spec_free(neg);
    toulmin_spec_free(bad_suffix);
    toulmin_spec_free(out);
}

static void test_transforms(void) {
    toulmin_context *c=new_ctx();
    const char *path[]={"out"};
    toulmin_spec *a[]={
        toulmin_in_spec_value("text",toulmin_value_string("Hello World!")),
        toulmin_out_spec("slug",path,1),
        toulmin_in_spec_value("html",toulmin_value_string("<p onclick='x()'>hi</p><script>evil()</script>")),
        toulmin_out_spec("sanitized",path,1)
    };
    ASSERT_NULL(tangostd_text_generate_slug(c,a,2,NULL));
    ASSERT_STR_EQ(toulmin_value_as_string(c->get(c,"out"),NULL),"hello-world");
    ASSERT_NULL(tangostd_text_sanitize_html(c,a+2,2,NULL));
    ASSERT_STR_EQ(toulmin_value_as_string(c->get(c,"out"),NULL),"<p>hi</p>");
    for (int i=0;i<4;i++) toulmin_spec_free(a[i]);
    toulmin_map_context_destroy(c);
}

void run_tests(void) {
    test_transforms();
    test_funcs();
    test_truncate_text();
}
