#define _POSIX_C_SOURCE 200809L
#include <tangstd/feature.h>

/* Funcs — feature 패키지의 TANGDOWN 호출 함수.
   기준 입력(region, key/value, percentage)은 형 있는 Spec RegionSpec, AttributeSpec, PercentageSpec으로도 온다. */
static const tangine_func_entry entries[] = {
    {"IsBetaUser", tangstd_feature_is_beta_user, NULL, "\n"
                                                        "in:\n"
                                                        "  beta: bool\n"},
    {"IsInternalStaff", tangstd_feature_is_internal_staff, NULL, "\n"
                                                                  "in:\n"
                                                                  "  internal: bool\n"},
    {"IsRegion", tangstd_feature_is_region, NULL, "\n"
                                                   "in:\n"
                                                   "  user-region: string\n"
                                                   "  region: string\n"},
    {"HasAttribute", tangstd_feature_has_attribute, NULL, "\n"
                                                           "in:\n"
                                                           "  attributes: map[string]any\n"
                                                           "  key: string\n"
                                                           "  value: any\n"},
    {"IsLegacyBrowser", tangstd_feature_is_legacy_browser, NULL, "\n"
                                                                  "in:\n"
                                                                  "  legacy-browser: bool\n"},
    {"IsUserInPercentage", tangstd_feature_is_user_in_percentage, NULL, "\n"
                                                                         "in:\n"
                                                                         "  user-id: string\n"
                                                                         "  percentage: float64\n"},
};

const tangine_registry tangstd_feature_funcs = {entries, sizeof entries / sizeof entries[0]};
