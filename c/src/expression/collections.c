#define _POSIX_C_SOURCE 200809L
#include <tangostd/expression.h>
#include "../internal/internal.h"
#include <regex.h>
#include <stdlib.h>
#include <string.h>

static toulmin_status result(double *v, void **ev, bool ok, toulmin_value *fact, toulmin_error *err) {
    *v = ok && !err ? 1 : -1;
    if (err) toulmin_value_release(fact);
    *ev = err ? toulmin_value_error(err) : fact;
    return TOULMIN_OK;
}

toulmin_status tangostd_expression_count_exceeds(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *x = NULL, *fact = NULL;
    int64_t limit = 0;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "value", TOULMIN_VALUE_ANY, &x);
    if (!err) err = tangostd__arg_int(ctx, specs, n_specs, "max", &limit);
    if (!err && limit < 0) err = toulmin_errorf("expression: max must be nonnegative");
    toulmin_value_kind k = toulmin_value_kind_of(x);
    if (!err && k != TOULMIN_VALUE_LIST && k != TOULMIN_VALUE_MAP && k != TOULMIN_VALUE_BYTES)
        err = toulmin_errorf("expression: expected list or map");
    int64_t count = (int64_t)toulmin_value_len(x);
    if (!err) {
        char *expected = tangostd__sprintf("count exceeds %lld", (long long)limit);
        fact = toulmin_fact(toulmin_value_string("value"), toulmin_value_string(expected), toulmin_value_int(count));
        free(expected);
    }
    toulmin_value_release(x);
    return result(out_verdict, out_evidence, count > limit, fact, err);
}

toulmin_status tangostd_expression_has_key(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *x = NULL, *fact = NULL;
    char *key = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "value", TOULMIN_VALUE_MAP, &x);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "key", &key);
    bool ok = !err && toulmin_value_map_get(x, key, NULL);
    if (!err) {
        char *expected = tangostd__sprintf("has key %s", key);
        fact = toulmin_fact(toulmin_value_string("value"), toulmin_value_string(expected), toulmin_value_bool(ok));
        free(expected);
    }
    free(key);
    toulmin_value_release(x);
    return result(out_verdict, out_evidence, ok, fact, err);
}

toulmin_status tangostd_expression_has_duplicates(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *xs = NULL, *dup = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "list", TOULMIN_VALUE_LIST, &xs);
    size_t n = toulmin_value_len(xs), cap = 1;
    while (cap < 2*n) cap *= 2;
    toulmin_value **seen = calloc(cap, sizeof *seen);
    if (!err && !seen) err = toulmin_errorf("out of memory");
    for (size_t i = 0; !err && i < n; i++) {
        toulmin_value *item = toulmin_value_list_at(xs, i);
        size_t len;
        const char *s = toulmin_value_as_string(item, &len);
        if (!s) { err = toulmin_errorf("expression: list[%zu] must be a string", i); break; }
        size_t j = 0;
        for (size_t k = 0; k < len; k++) j = j * 31 + (unsigned char)s[k];
        j &= cap - 1;
        while (seen[j] && (len != toulmin_value_len(seen[j]) ||
                memcmp(s, toulmin_value_as_string(seen[j], NULL), len))) j = (j+1) & (cap-1);
        if (seen[j] && !dup) dup = item;
        seen[j] = item;
    }
    free(seen);
    toulmin_value *fact = toulmin_fact(toulmin_value_string("list"), toulmin_value_string("duplicate string"), toulmin_value_retain(dup));
    bool ok = dup != NULL;
    toulmin_value_release(xs);
    return result(out_verdict, out_evidence, ok, fact, err);
}

toulmin_status tangostd_expression_matches_pattern(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *x = NULL;
    char *pattern = NULL;
    bool ok = false;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "value", TOULMIN_VALUE_STRING, &x);
    if (!err) err = tangostd__arg_string(ctx, specs, n_specs, "pattern", &pattern);
    regex_t re;
    if (!err) {
        int rc = regcomp(&re, pattern, REG_EXTENDED | REG_NOSUB);
        if (rc) err = toulmin_errorf("expression: invalid pattern: %s", pattern);
        else {
            ok = regexec(&re, toulmin_value_as_string(x, NULL), 0, NULL, 0) == 0;
            regfree(&re);
        }
    }
    free(pattern);
    return result(out_verdict, out_evidence, ok, x, err);
}

toulmin_error *tangostd_expression_each(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data) {
    (void)user_data;
    toulmin_value *xs = NULL, *cb = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "items", TOULMIN_VALUE_LIST, &xs);
    if (!err) err = tangostd__arg_ptr(ctx, specs, n_specs, "do", "toulmin.FuncEntry", &cb);
    const toulmin_func_entry *entry = toulmin_value_ptr_data(cb);
    if (!err && (!entry || !entry->do_fn)) err = toulmin_errorf("Each: nil callback");
    const char *path[] = {"item"};
    toulmin_spec *in = toulmin_in_spec_path("item", path, 1);
    if (!err && !in) err = toulmin_errorf("Each: out of memory");
    for (size_t i = 0; !err && i < toulmin_value_len(xs); i++) {
        toulmin_context *child = toulmin_map_context_create();
        if (!child) { err = toulmin_errorf("Each: out of memory"); break; }
        toulmin_map_context_set_value_destructor(child, toulmin_value_release);
        child->set(child, "item", toulmin_value_retain(toulmin_value_list_at(xs, i)));
        err = entry->do_fn(child, &in, 1, NULL);
        if (err) err = toulmin_error_wrap(err, "Each[%zu]", i);
        toulmin_map_context_destroy(child);
    }
    toulmin_spec_free(in);
    toulmin_value_release(xs);
    toulmin_value_release(cb);
    return err;
}
