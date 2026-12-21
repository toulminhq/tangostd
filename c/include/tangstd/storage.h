#ifndef TANGSTD_STORAGE_H
#define TANGSTD_STORAGE_H
#include <tangine/tangine.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S3 adapter passed as user_data. Inputs are borrowed. A signed GET
   returns a malloc-allocated URL. The transport handles credentials. */
typedef struct tangstd_storage_transport {
    void *self;
    tangine_error *(*request)(void *self, const char *method, const char *endpoint, const char *region,
                              const char *bucket, const char *key, const void *data, size_t len,
                              const char *content_type, int64_t expires, char **signed_url);
} tangstd_storage_transport;

tangine_error *tangstd_storage_upload_file(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);
tangine_error *tangstd_storage_delete_file(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);
tangine_error *tangstd_storage_presign_url(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);

extern const tangine_registry tangstd_storage_funcs;

#ifdef __cplusplus
}
#endif
#endif
