#define _POSIX_C_SOURCE 200809L
#include "feature_internal.h"

#include <stdlib.h>
#include <string.h>

/* 규칙: IsBetaUser, IsInternalStaff, IsLegacyBrowser, IsRegion, HasAttribute, IsUserInPercentage */

/* 판정 v와 근거(오류면 가져가 값으로 싼다)를 내보낸다. */
static tangine_status verdict(double v, tangine_error *err, double *out_verdict, void **out_evidence) {
    *out_verdict = v;
    *out_evidence = err ? tangine_value_error(err) : NULL;
    return TANGINE_OK;
}

/* OptArg[bool](name)이 true면 +1. 형이 다르면 -1(근거 오류). */
static tangine_status opt_bool_flag(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                    const char *name, double *out_verdict, void **out_evidence) {
    bool b = false;
    tangine_error *err = tangstd__opt_bool(ctx, specs, n_specs, name, &b);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    return verdict(b ? 1 : -1, NULL, out_verdict, out_evidence);
}

tangine_status tangstd_feature_is_beta_user(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return opt_bool_flag(ctx, specs, n_specs, "beta", out_verdict, out_evidence);
}

tangine_status tangstd_feature_is_internal_staff(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return opt_bool_flag(ctx, specs, n_specs, "internal", out_verdict, out_evidence);
}

tangine_status tangstd_feature_is_legacy_browser(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return opt_bool_flag(ctx, specs, n_specs, "legacy-browser", out_verdict, out_evidence);
}

tangine_status tangstd_feature_is_region(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    char *user_region = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "user-region", &user_region);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    char *region = NULL;
    tangstd_feature_region_spec *rs = tangstd__feature_region_spec_of(specs, n_specs);
    if (rs) {
        region = strdup(rs->region);
        if (!region) err = tangine_errorf("out of memory");
    } else {
        err = tangstd__arg_string(ctx, specs, n_specs, "region", &region);
    }
    if (err) {
        free(user_region);
        return verdict(-1, err, out_verdict, out_evidence);
    }
    bool same = strcmp(user_region, region) == 0;
    free(user_region);
    free(region);
    return verdict(same ? 1 : -1, NULL, out_verdict, out_evidence);
}

tangine_status tangstd_feature_has_attribute(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    tangine_value *attrs = NULL;
    tangine_error *err = tangine_arg(ctx, specs, n_specs, "attributes", TANGINE_VALUE_MAP, &attrs);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    char *key = NULL;
    tangine_value *value = NULL;
    tangstd_feature_attribute_spec *as = tangstd__feature_attribute_spec_of(specs, n_specs);
    if (as) {
        key = strdup(as->key);
        if (!key) err = tangine_errorf("out of memory");
        value = tangine_value_retain(as->value);
    } else if ((err = tangstd__arg_string(ctx, specs, n_specs, "key", &key)) == NULL) {
        if (!tangine_specs_get(ctx, specs, n_specs, "value", &value))
            err = tangine_errorf("feature: missing input \"%s\"", "value");
    }
    double v = -1;
    if (!err) {
        tangine_value *got = NULL;
        bool present = tangine_value_map_get(attrs, key, &got);
        if (present && tangstd__feature_same_attr(got, value)) v = 1;
    }
    free(key);
    tangine_value_release(value);
    tangine_value_release(attrs);
    return verdict(v, err, out_verdict, out_evidence);
}

tangine_status tangstd_feature_is_user_in_percentage(tangine_context *ctx, tangine_spec *const *specs,
                                                      size_t n_specs, void *user_data, double *out_verdict,
                                                      void **out_evidence) {
    (void)user_data;
    char *id = NULL;
    tangine_error *err = tangstd__arg_string(ctx, specs, n_specs, "user-id", &id);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    double pct;
    tangstd_feature_percentage_spec *ps = tangstd__feature_percentage_spec_of(specs, n_specs);
    if (ps) pct = ps->percentage;
    else if ((err = tangstd__feature_arg_num(ctx, specs, n_specs, "percentage", &pct)) != NULL) {
        free(id);
        return verdict(-1, err, out_verdict, out_evidence);
    }
    double h = tangstd__feature_hash_percentage(id);
    free(id);
    return verdict(h >= pct ? -1 : 1, NULL, out_verdict, out_evidence);
}
