#define _POSIX_C_SOURCE 200809L
#include <tangstd/image.h>

static const tangine_func_entry entries[] = {
    {"Thumbnail", NULL, tangstd_image_thumbnail, "\nin:\n  data: \"[]byte\"\nout:\n  data: \"[]byte\"\n"},
    {"OgImage", NULL, tangstd_image_og_image, "\nin:\n  data: \"[]byte\"\nout:\n  data: \"[]byte\"\n"},
};

const tangine_registry tangstd_image_funcs = {entries, sizeof entries / sizeof entries[0]};
