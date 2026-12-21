#define _POSIX_C_SOURCE 200809L
#include <tangstd/expression.h>
#include "../internal/internal.h"
#include <regex.h>
#include <stdlib.h>
#include <string.h>

static tangine_status result(double *v, void **ev, bool ok, tangine_value *fact, tangine_error *err) {
    *v = ok && !err ? 1 : -1;
    if (err) tangine_value_release(fact);
    *ev = err ? tangine_value_error(err) : fact;
    return TANGINE_OK;
}

tangine_status tangstd_expression_count_exceeds(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    tangine_value *x = NULL, *fact = NULL;
    int64_t limit = 0;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "value", TANGINE_VALUE_ANY, &x);
    if (!err) err = tangstd__arg_int(ctx, specs, n_specs, "max", &limit);
    if (!err && limit < 0) err = tangine_errorf("expression: max must be nonnegative");
    tangine_value_kind k = tangine_value_kind_of(x);
    if (!err && k != TANGINE_VALUE_LIST && k != TANGINE_VALUE_MAP && k != TANGINE_VALUE_BYTES)
        err = tangine_errorf("expression: expected list or map");
    int64_t count = (int64_t)tangine_value_len(x);
    if (!err) {
        char *expected = tangstd__sprintf("count exceeds %lld", (long long)limit);
        fact = tangine_fact(tangine_value_string("value"), tangine_value_string(expected), tangine_value_int(count));
        free(expected);
    }
    tangine_value_release(x);
    return result(out_verdict, out_evidence, count > limit, fact, err);
}

tangine_status tangstd_expression_has_key(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    tangine_value *x = NULL, *fact = NULL;
    char *key = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "value", TANGINE_VALUE_MAP, &x);
    if (!err) err = tangstd__arg_string(ctx, specs, n_specs, "key", &key);
    bool ok = !err && tangine_value_map_get(x, key, NULL);
    if (!err) {
        char *expected = tangstd__sprintf("has key %s", key);
        fact = tangine_fact(tangine_value_string("value"), tangine_value_string(expected), tangine_value_bool(ok));
        free(expected);
    }
    free(key);
    tangine_value_release(x);
    return result(out_verdict, out_evidence, ok, fact, err);
}

tangine_status tangstd_expression_has_duplicates(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    tangine_value *xs = NULL, *dup = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "list", TANGINE_VALUE_LIST, &xs);
    size_t n = tangine_value_len(xs), cap = 1;
    while (cap < 2*n) cap *= 2;
    tangine_value **seen = calloc(cap, sizeof *seen);
    if (!err && !seen) err = tangine_errorf("out of memory");
    for (size_t i = 0; !err && i < n; i++) {
        tangine_value *item = tangine_value_list_at(xs, i);
        size_t len;
        const char *s = tangine_value_as_string(item, &len);
        if (!s) { err = tangine_errorf("expression: list[%zu] must be a string", i); break; }
        size_t j = 0;
        for (size_t k = 0; k < len; k++) j = j * 31 + (unsigned char)s[k];
        j &= cap - 1;
        while (seen[j] && (len != tangine_value_len(seen[j]) ||
                memcmp(s, tangine_value_as_string(seen[j], NULL), len))) j = (j+1) & (cap-1);
        if (seen[j] && !dup) dup = item;
        seen[j] = item;
    }
    free(seen);
    tangine_value *fact = tangine_fact(tangine_value_string("list"), tangine_value_string("duplicate string"), tangine_value_retain(dup));
    bool ok = dup != NULL;
    tangine_value_release(xs);
    return result(out_verdict, out_evidence, ok, fact, err);
}

tangine_status tangstd_expression_matches_pattern(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    tangine_value *x = NULL;
    char *pattern = NULL;
    bool ok = false;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "value", TANGINE_VALUE_STRING, &x);
    if (!err) err = tangstd__arg_string(ctx, specs, n_specs, "pattern", &pattern);
    regex_t re;
    if (!err) {
        int rc = regcomp(&re, pattern, REG_EXTENDED | REG_NOSUB);
        if (rc) err = tangine_errorf("expression: invalid pattern: %s", pattern);
        else {
            ok = regexec(&re, tangine_value_as_string(x, NULL), 0, NULL, 0) == 0;
            regfree(&re);
        }
    }
    free(pattern);
    return result(out_verdict, out_evidence, ok, x, err);
}

tangine_error *tangstd_expression_each(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    tangine_value *xs = NULL, *cb = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "items", TANGINE_VALUE_LIST, &xs);
    if (!err) err = tangstd__arg_ptr(ctx, specs, n_specs, "do", "tangine.FuncEntry", &cb);
    const tangine_func_entry *entry = tangine_value_ptr_data(cb);
    if (!err && (!entry || !entry->do_fn)) err = tangine_errorf("Each: nil callback");
    const char *path[] = {"item"};
    tangine_spec *in = tangine_in_spec_path("item", path, 1);
    if (!err && !in) err = tangine_errorf("Each: out of memory");
    for (size_t i = 0; !err && i < tangine_value_len(xs); i++) {
        tangine_context *child = tangine_map_context_create();
        if (!child) { err = tangine_errorf("Each: out of memory"); break; }
        tangine_map_context_set_value_destructor(child, tangine_value_release);
        child->set(child, "item", tangine_value_retain(tangine_value_list_at(xs, i)));
        err = entry->do_fn(child, &in, 1, NULL);
        if (err) err = tangine_error_wrap(err, "Each[%zu]", i);
        tangine_map_context_destroy(child);
    }
    tangine_spec_free(in);
    tangine_value_release(xs);
    tangine_value_release(cb);
    return err;
}
