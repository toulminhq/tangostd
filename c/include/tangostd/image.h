#ifndef TANGOSTD_IMAGE_H
#define TANGOSTD_IMAGE_H
#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

toulmin_error *tangostd_image_thumbnail(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
toulmin_error *tangostd_image_og_image(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);

extern const toulmin_registry tangostd_image_funcs;

#ifdef __cplusplus
}
#endif
#endif
