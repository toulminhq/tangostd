#define _POSIX_C_SOURCE 200809L
#include <tangstd/text.h>

static const tangine_func_entry entries[] = {
    {"GenerateSlug", NULL, tangstd_text_generate_slug, "\nin:\n  text: string\nout:\n  slug: string\n"},
    {"SanitizeHTML", NULL, tangstd_text_sanitize_html, "\nin:\n  html: string\nout:\n  sanitized: string\n"},
    {"TruncateText", NULL, tangstd_text_truncate_text, "\nin:\n  text: string\n  max-length: int64\n  suffix: string\nout:\n  truncated: string\n"},
};

const tangine_registry tangstd_text_funcs = {entries, sizeof entries / sizeof entries[0]};
