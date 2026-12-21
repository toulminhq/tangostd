#ifndef TANGSTD_AUTHZ_H
#define TANGSTD_AUTHZ_H
#include <tangine/tangine.h>

#ifdef __cplusplus
extern "C" {
#endif

/* user_data: borrowed, trusted tangine_func_entry* containing a rule.
   After input validation the policy receives the original ctx/specs and
   NULL user_data. It must transfer a tangine_value* or NULL as evidence.
   Only a successful +1 with no error evidence grants access.
   DISABLE_AUTHZ=1 bypasses input checks and policy invocation. */
tangine_status tangstd_authz_check(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);

extern const tangine_registry tangstd_authz_funcs;

#ifdef __cplusplus
}
#endif
#endif
