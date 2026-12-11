#define _POSIX_C_SOURCE 200809L
#include "feature_internal.h"

#include <stdlib.h>
#include <string.h>

/* 규칙: IsBetaUser, IsInternalStaff, IsLegacyBrowser, IsRegion, HasAttribute, IsUserInPercentage */

/* 판정 v와 근거(오류면 가져가 값으로 싼다)를 내보낸다. */
static toulmin_status verdict(double v, toulmin_error *err, double *out_verdict, void **out_evidence) {
    *out_verdict = v;
    *out_evidence = err ? toulmin_value_error(err) : NULL;
    return TOULMIN_OK;
}

/* OptArg[bool](name)이 true면 +1. 형이 다르면 -1(근거 오류). */
static toulmin_status opt_bool_flag(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                    const char *name, double *out_verdict, void **out_evidence) {
    bool b = false;
    toulmin_error *err = tangostd__opt_bool(ctx, specs, n_specs, name, &b);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    return verdict(b ? 1 : -1, NULL, out_verdict, out_evidence);
}

toulmin_status tangostd_feature_is_beta_user(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return opt_bool_flag(ctx, specs, n_specs, "beta", out_verdict, out_evidence);
}

toulmin_status tangostd_feature_is_internal_staff(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return opt_bool_flag(ctx, specs, n_specs, "internal", out_verdict, out_evidence);
}

toulmin_status tangostd_feature_is_legacy_browser(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    return opt_bool_flag(ctx, specs, n_specs, "legacy-browser", out_verdict, out_evidence);
}

toulmin_status tangostd_feature_is_region(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    char *user_region = NULL;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "user-region", &user_region);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    char *region = NULL;
    tangostd_feature_region_spec *rs = tangostd__feature_region_spec_of(specs, n_specs);
    if (rs) {
        region = strdup(rs->region);
        if (!region) err = toulmin_errorf("out of memory");
    } else {
        err = tangostd__arg_string(ctx, specs, n_specs, "region", &region);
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

toulmin_status tangostd_feature_has_attribute(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    toulmin_value *attrs = NULL;
    toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "attributes", TOULMIN_VALUE_MAP, &attrs);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    char *key = NULL;
    toulmin_value *value = NULL;
    tangostd_feature_attribute_spec *as = tangostd__feature_attribute_spec_of(specs, n_specs);
    if (as) {
        key = strdup(as->key);
        if (!key) err = toulmin_errorf("out of memory");
        value = toulmin_value_retain(as->value);
    } else if ((err = tangostd__arg_string(ctx, specs, n_specs, "key", &key)) == NULL) {
        if (!toulmin_specs_get(ctx, specs, n_specs, "value", &value))
            err = toulmin_errorf("feature: missing input \"%s\"", "value");
    }
    double v = -1;
    if (!err) {
        toulmin_value *got = NULL;
        bool present = toulmin_value_map_get(attrs, key, &got);
        if (present && tangostd__feature_same_attr(got, value)) v = 1;
    }
    free(key);
    toulmin_value_release(value);
    toulmin_value_release(attrs);
    return verdict(v, err, out_verdict, out_evidence);
}

toulmin_status tangostd_feature_is_user_in_percentage(toulmin_context *ctx, toulmin_spec *const *specs,
                                                      size_t n_specs, void *user_data, double *out_verdict,
                                                      void **out_evidence) {
    (void)user_data;
    char *id = NULL;
    toulmin_error *err = tangostd__arg_string(ctx, specs, n_specs, "user-id", &id);
    if (err) return verdict(-1, err, out_verdict, out_evidence);
    double pct;
    tangostd_feature_percentage_spec *ps = tangostd__feature_percentage_spec_of(specs, n_specs);
    if (ps) pct = ps->percentage;
    else if ((err = tangostd__feature_arg_num(ctx, specs, n_specs, "percentage", &pct)) != NULL) {
        free(id);
        return verdict(-1, err, out_verdict, out_evidence);
    }
    double h = tangostd__feature_hash_percentage(id);
    free(id);
    return verdict(h >= pct ? -1 : 1, NULL, out_verdict, out_evidence);
}
