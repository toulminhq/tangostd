#define _POSIX_C_SOURCE 200809L
#include <tangostd/text.h>

/* Funcs — text 패키지의 TANGO 호출 함수. Go에는 GenerateSlug, SanitizeHTML도 있으나 옮기지 않았다. */
static const toulmin_func_entry entries[] = {
    {"TruncateText", NULL, tangostd_text_truncate_text, "\n"
                                                        "in:\n"
                                                        "  text: string\n"
                                                        "  max-length: int64\n"
                                                        "  suffix: string\n"
                                                        "out:\n"
                                                        "  truncated: string\n"},
};

const toulmin_registry tangostd_text_funcs = {entries, sizeof entries / sizeof entries[0]};
