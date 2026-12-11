#define _POSIX_C_SOURCE 200809L
#include <tangostd/feature.h>

/* Funcs — feature 패키지의 TANGO 호출 함수.
   기준 입력(region, key/value, percentage)은 형 있는 Spec RegionSpec, AttributeSpec, PercentageSpec으로도 온다. */
static const toulmin_func_entry entries[] = {
    {"IsBetaUser", tangostd_feature_is_beta_user, NULL, "\n"
                                                        "in:\n"
                                                        "  beta: bool\n"},
    {"IsInternalStaff", tangostd_feature_is_internal_staff, NULL, "\n"
                                                                  "in:\n"
                                                                  "  internal: bool\n"},
    {"IsRegion", tangostd_feature_is_region, NULL, "\n"
                                                   "in:\n"
                                                   "  user-region: string\n"
                                                   "  region: string\n"},
    {"HasAttribute", tangostd_feature_has_attribute, NULL, "\n"
                                                           "in:\n"
                                                           "  attributes: map[string]any\n"
                                                           "  key: string\n"
                                                           "  value: any\n"},
    {"IsLegacyBrowser", tangostd_feature_is_legacy_browser, NULL, "\n"
                                                                  "in:\n"
                                                                  "  legacy-browser: bool\n"},
    {"IsUserInPercentage", tangostd_feature_is_user_in_percentage, NULL, "\n"
                                                                         "in:\n"
                                                                         "  user-id: string\n"
                                                                         "  percentage: float64\n"},
};

const toulmin_registry tangostd_feature_funcs = {entries, sizeof entries / sizeof entries[0]};
