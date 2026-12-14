#ifndef TANGOSTD_AUTHZ_H
#define TANGOSTD_AUTHZ_H
#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

toulmin_status tangostd_authz_check(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);

extern const toulmin_registry tangostd_authz_funcs;

#ifdef __cplusplus
}
#endif
#endif
