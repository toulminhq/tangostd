#ifndef TANGSTD_IMAGE_H
#define TANGSTD_IMAGE_H
#include <tangine/tangine.h>

#ifdef __cplusplus
extern "C" {
#endif

tangine_error *tangstd_image_thumbnail(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);
tangine_error *tangstd_image_og_image(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);

extern const tangine_registry tangstd_image_funcs;

#ifdef __cplusplus
}
#endif
#endif
