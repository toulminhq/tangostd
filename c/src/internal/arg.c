#define _POSIX_C_SOURCE 200809L
#include "internal.h"

#include <stdlib.h>
#include <string.h>

typedef toulmin_error *(*reader)(toulmin_context *, toulmin_spec *const *, size_t, const char *, toulmin_value_kind,
                                 toulmin_value **);

static toulmin_error *read_string(reader r, toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                  const char *name, char **out) {
    *out = NULL;
    toulmin_value *v = NULL;
    toulmin_error *e = r(ctx, specs, n, name, TOULMIN_VALUE_STRING, &v);
    if (e) return e;
    size_t len = 0;
    const char *s = v ? toulmin_value_as_string(v, &len) : "";
    *out = malloc(len + 1);
    if (*out) { memcpy(*out, s, len); (*out)[len] = '\0'; }
    toulmin_value_release(v);
    return *out ? NULL : toulmin_errorf("out of memory");
}

toulmin_error *tangostd__arg_string(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, char **out) {
    return read_string(toulmin_arg, ctx, specs, n, name, out);
}
toulmin_error *tangostd__opt_string(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, char **out) {
    return read_string(toulmin_opt_arg, ctx, specs, n, name, out);
}

#define SCALAR(fn, ty, kind, get, zero, r)                                                                    \
    toulmin_error *fn(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, ty *out) { \
        *out = zero;                                                                                         \
        toulmin_value *v = NULL;                                                                             \
        toulmin_error *e = r(ctx, specs, n, name, kind, &v);                                                 \
        if (e) return e;                                                                                     \
        if (v) *out = get(v);                                                                                \
        toulmin_value_release(v);                                                                            \
        return NULL;                                                                                         \
    }

SCALAR(tangostd__arg_int, int64_t, TOULMIN_VALUE_INT, toulmin_value_as_int, 0, toulmin_arg)
SCALAR(tangostd__opt_int, int64_t, TOULMIN_VALUE_INT, toulmin_value_as_int, 0, toulmin_opt_arg)
SCALAR(tangostd__arg_float, double, TOULMIN_VALUE_FLOAT, toulmin_value_as_float, 0, toulmin_arg)
SCALAR(tangostd__opt_float, double, TOULMIN_VALUE_FLOAT, toulmin_value_as_float, 0, toulmin_opt_arg)
SCALAR(tangostd__arg_bool, bool, TOULMIN_VALUE_BOOL, toulmin_value_as_bool, false, toulmin_arg)
SCALAR(tangostd__opt_bool, bool, TOULMIN_VALUE_BOOL, toulmin_value_as_bool, false, toulmin_opt_arg)

static toulmin_error *read_ptr(reader r, toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                               const char *type, toulmin_value **out) {
    *out = NULL;
    toulmin_value *v = NULL;
    toulmin_error *e = r(ctx, specs, n, name, TOULMIN_VALUE_ANY, &v);
    if (e) return e;
    if (!v) return NULL;
    const char *t = toulmin_value_ptr_type(v);
    if (!t || strcmp(t, type) != 0) {
        e = toulmin_errorf("toulmin: input \"%s\": want %s, got %s", name, type, toulmin_value_type_name(v));
        toulmin_value_release(v);
        return e;
    }
    *out = v;
    return NULL;
}

toulmin_error *tangostd__arg_ptr(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                 const char *type, toulmin_value **out) {
    return read_ptr(toulmin_arg, ctx, specs, n, name, type, out);
}
toulmin_error *tangostd__opt_ptr(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                 const char *type, toulmin_value **out) {
    return read_ptr(toulmin_opt_arg, ctx, specs, n, name, type, out);
}

static toulmin_error *read_strings(reader r, toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                   const char *name, toulmin_value **out) {
    *out = NULL;
    toulmin_value *v = NULL;
    toulmin_error *e = r(ctx, specs, n, name, TOULMIN_VALUE_LIST, &v);
    if (e) return e;
    for (size_t i = 0; v && i < toulmin_value_len(v); i++) {
        if (toulmin_value_kind_of(toulmin_value_list_at(v, i)) != TOULMIN_VALUE_STRING) {
            e = toulmin_errorf("toulmin: input \"%s\": want []string, got %s", name, toulmin_value_type_name(v));
            toulmin_value_release(v);
            return e;
        }
    }
    *out = v;
    return NULL;
}

toulmin_error *tangostd__arg_strings(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                     toulmin_value **out) {
    return read_strings(toulmin_arg, ctx, specs, n, name, out);
}
toulmin_error *tangostd__opt_strings(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                     toulmin_value **out) {
    return read_strings(toulmin_opt_arg, ctx, specs, n, name, out);
}
