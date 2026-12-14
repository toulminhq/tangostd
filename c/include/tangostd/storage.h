#ifndef TANGOSTD_STORAGE_H
#define TANGOSTD_STORAGE_H
#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S3 adapter passed as user_data. Inputs are borrowed. A signed GET
   returns a malloc-allocated URL. The transport handles credentials. */
typedef struct tangostd_storage_transport {
    void *self;
    toulmin_error *(*request)(void *self, const char *method, const char *endpoint, const char *region,
                              const char *bucket, const char *key, const void *data, size_t len,
                              const char *content_type, int64_t expires, char **signed_url);
} tangostd_storage_transport;

toulmin_error *tangostd_storage_upload_file(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
toulmin_error *tangostd_storage_delete_file(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
toulmin_error *tangostd_storage_presign_url(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);

extern const toulmin_registry tangostd_storage_funcs;

#ifdef __cplusplus
}
#endif
#endif
