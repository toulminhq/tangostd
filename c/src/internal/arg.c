#define _POSIX_C_SOURCE 200809L
#include "internal.h"

#include <stdlib.h>
#include <string.h>

typedef tangine_error *(*reader)(tangine_context *, tangine_spec *const *, size_t, const char *, tangine_value_kind,
                                 tangine_value **);

static tangine_error *read_string(reader r, tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                  const char *name, char **out) {
    *out = NULL;
    tangine_value *v = NULL;
    tangine_error *e = r(ctx, specs, n, name, TANGINE_VALUE_STRING, &v);
    if (e) return e;
    size_t len = 0;
    const char *s = v ? tangine_value_as_string(v, &len) : "";
    *out = malloc(len + 1);
    if (*out) { memcpy(*out, s, len); (*out)[len] = '\0'; }
    tangine_value_release(v);
    return *out ? NULL : tangine_errorf("out of memory");
}

tangine_error *tangstd__arg_string(tangine_context *ctx, tangine_spec *const *specs, size_t n, const char *name, char **out) {
    return read_string(tangine_arg, ctx, specs, n, name, out);
}
tangine_error *tangstd__opt_string(tangine_context *ctx, tangine_spec *const *specs, size_t n, const char *name, char **out) {
    return read_string(tangine_opt_arg, ctx, specs, n, name, out);
}

#define SCALAR(fn, ty, kind, get, zero, r)                                                                    \
    tangine_error *fn(tangine_context *ctx, tangine_spec *const *specs, size_t n, const char *name, ty *out) { \
        *out = zero;                                                                                         \
        tangine_value *v = NULL;                                                                             \
        tangine_error *e = r(ctx, specs, n, name, kind, &v);                                                 \
        if (e) return e;                                                                                     \
        if (v) *out = get(v);                                                                                \
        tangine_value_release(v);                                                                            \
        return NULL;                                                                                         \
    }

SCALAR(tangstd__arg_int, int64_t, TANGINE_VALUE_INT, tangine_value_as_int, 0, tangine_arg)
SCALAR(tangstd__opt_int, int64_t, TANGINE_VALUE_INT, tangine_value_as_int, 0, tangine_opt_arg)
SCALAR(tangstd__arg_float, double, TANGINE_VALUE_FLOAT, tangine_value_as_float, 0, tangine_arg)
SCALAR(tangstd__opt_float, double, TANGINE_VALUE_FLOAT, tangine_value_as_float, 0, tangine_opt_arg)
SCALAR(tangstd__arg_bool, bool, TANGINE_VALUE_BOOL, tangine_value_as_bool, false, tangine_arg)
SCALAR(tangstd__opt_bool, bool, TANGINE_VALUE_BOOL, tangine_value_as_bool, false, tangine_opt_arg)

static tangine_error *read_ptr(reader r, tangine_context *ctx, tangine_spec *const *specs, size_t n, const char *name,
                               const char *type, tangine_value **out) {
    *out = NULL;
    tangine_value *v = NULL;
    tangine_error *e = r(ctx, specs, n, name, TANGINE_VALUE_ANY, &v);
    if (e) return e;
    if (!v) return NULL;
    const char *t = tangine_value_ptr_type(v);
    if (!t || strcmp(t, type) != 0) {
        e = tangine_errorf("tangine: input \"%s\": want %s, got %s", name, type, tangine_value_type_name(v));
        tangine_value_release(v);
        return e;
    }
    *out = v;
    return NULL;
}

tangine_error *tangstd__arg_ptr(tangine_context *ctx, tangine_spec *const *specs, size_t n, const char *name,
                                 const char *type, tangine_value **out) {
    return read_ptr(tangine_arg, ctx, specs, n, name, type, out);
}
tangine_error *tangstd__opt_ptr(tangine_context *ctx, tangine_spec *const *specs, size_t n, const char *name,
                                 const char *type, tangine_value **out) {
    return read_ptr(tangine_opt_arg, ctx, specs, n, name, type, out);
}

static tangine_error *read_strings(reader r, tangine_context *ctx, tangine_spec *const *specs, size_t n,
                                   const char *name, tangine_value **out) {
    *out = NULL;
    tangine_value *v = NULL;
    tangine_error *e = r(ctx, specs, n, name, TANGINE_VALUE_LIST, &v);
    if (e) return e;
    for (size_t i = 0; v && i < tangine_value_len(v); i++) {
        if (tangine_value_kind_of(tangine_value_list_at(v, i)) != TANGINE_VALUE_STRING) {
            e = tangine_errorf("tangine: input \"%s\": want []string, got %s", name, tangine_value_type_name(v));
            tangine_value_release(v);
            return e;
        }
    }
    *out = v;
    return NULL;
}

tangine_error *tangstd__arg_strings(tangine_context *ctx, tangine_spec *const *specs, size_t n, const char *name,
                                     tangine_value **out) {
    return read_strings(tangine_arg, ctx, specs, n, name, out);
}
tangine_error *tangstd__opt_strings(tangine_context *ctx, tangine_spec *const *specs, size_t n, const char *name,
                                     tangine_value **out) {
    return read_strings(tangine_opt_arg, ctx, specs, n, name, out);
}
