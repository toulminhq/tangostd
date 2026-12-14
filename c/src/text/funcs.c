#define _POSIX_C_SOURCE 200809L
#include <tangostd/text.h>

static const toulmin_func_entry entries[] = {
    {"GenerateSlug", NULL, tangostd_text_generate_slug, "\nin:\n  text: string\nout:\n  slug: string\n"},
    {"SanitizeHTML", NULL, tangostd_text_sanitize_html, "\nin:\n  html: string\nout:\n  sanitized: string\n"},
    {"TruncateText", NULL, tangostd_text_truncate_text, "\nin:\n  text: string\n  max-length: int64\n  suffix: string\nout:\n  truncated: string\n"},
};

const toulmin_registry tangostd_text_funcs = {entries, sizeof entries / sizeof entries[0]};
