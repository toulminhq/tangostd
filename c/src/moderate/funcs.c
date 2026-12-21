#include <tangstd/moderate.h>

static const tangine_func_entry entries[] = {
    {"IsVerifiedUser", tangstd_moderate_is_verified_user, NULL, "\n"
     "in:\n"
     "  verified: bool\n"},
    {"IsTrustedUser", tangstd_moderate_is_trusted_user, NULL, "\n"
     "in:\n"
     "  trust-score: float64\n"
     "  min-score: float64\n"},
    {"ClassificationExceeds", tangstd_moderate_classification_exceeds, NULL, "\n"
     "in:\n"
     "  body: string\n"
     "  category: string\n  threshold: float64\n  classifier: Classifier\n"},
    {"IsNewsContext", tangstd_moderate_is_news_context, NULL, "\n"
     "in:\n"
     "  channel-type: string\n"},
    {"IsEducational", tangstd_moderate_is_educational, NULL, "\n"
     "in:\n"
     "  channel-type: string\n"},
    {"IsAdultChannel", tangstd_moderate_is_adult_channel, NULL, "\n"
     "in:\n"
     "  age-gated: bool\n"},
    {"HasMinPosts", tangstd_moderate_has_min_posts, NULL, "\n"
     "in:\n"
     "  post-count: int64\n"
     "  min-posts: int64\n"},
};

const tangine_registry tangstd_moderate_funcs = {entries, sizeof entries / sizeof entries[0]};
