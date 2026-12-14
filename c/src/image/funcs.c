#define _POSIX_C_SOURCE 200809L
#include <tangostd/image.h>

static const toulmin_func_entry entries[] = {
    {"Thumbnail", NULL, tangostd_image_thumbnail, "\nin:\n  data: \"[]byte\"\nout:\n  data: \"[]byte\"\n"},
    {"OgImage", NULL, tangostd_image_og_image, "\nin:\n  data: \"[]byte\"\nout:\n  data: \"[]byte\"\n"},
};

const toulmin_registry tangostd_image_funcs = {entries, sizeof entries / sizeof entries[0]};
