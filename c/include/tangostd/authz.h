#ifndef TANGOSTD_AUTHZ_H
#define TANGOSTD_AUTHZ_H
#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

/* user_data: borrowed, trusted toulmin_func_entry* containing a rule.
   After input validation the policy receives the original ctx/specs and
   NULL user_data. It must transfer a toulmin_value* or NULL as evidence.
   Only a successful +1 with no error evidence grants access.
   DISABLE_AUTHZ=1 bypasses input checks and policy invocation. */
toulmin_status tangostd_authz_check(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);

extern const toulmin_registry tangostd_authz_funcs;

#ifdef __cplusplus
}
#endif
#endif
