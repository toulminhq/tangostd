#define _POSIX_C_SOURCE 200809L
#include "state_internal.h"
#include "../internal/internal.h"

#include <stdlib.h>
#include <string.h>

/* 두 입력을 scalarArg로 읽어 값이 같으면 +1, 아니면 -1. 입력 오류는 -1 + 오류 근거. */
static void tangostd__state_compare(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                    const char *a_name, const char *b_name, double *out_verdict,
                                    void **out_evidence) {
    *out_verdict = -1;
    *out_evidence = NULL;
    char *a = NULL, *b = NULL;
    toulmin_error *err = tangostd__state_scalar_arg(ctx, specs, n_specs, a_name, &a);
    if (!err) err = tangostd__state_scalar_arg(ctx, specs, n_specs, b_name, &b);
    if (err) {
        *out_evidence = toulmin_value_error(err);
    } else if (b[0] != '\0' && strcmp(a, b) == 0) {
        *out_verdict = 1;
    }
    free(a);
    free(b);
}

/* IsCurrentState: current-state == from(값 비교)이면 +1 */
toulmin_status tangostd_state_is_current_state(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    tangostd__state_compare(ctx, specs, n_specs, "from", "current-state", out_verdict, out_evidence);
    return TOULMIN_OK;
}

/* IsOwner: user-id == resource-owner-id(값 비교)이면 +1. OwnerSpec은 읽지 않는다. */
toulmin_status tangostd_state_is_owner(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                       void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    tangostd__state_compare(ctx, specs, n_specs, "user-id", "resource-owner-id", out_verdict, out_evidence);
    return TOULMIN_OK;
}

/* IsExpired: 지금이 expires-at(ExpirySpec 우선, 아니면 입력) 뒤면 +1 */
toulmin_status tangostd_state_is_expired(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                         void *user_data, double *out_verdict, void **out_evidence) {
    (void)user_data;
    *out_verdict = -1;
    *out_evidence = NULL;
    int64_t expires_at;
    /* specs.Find("ExpirySpec").(*ExpirySpec): 이름으로 찾고 형(vtable)으로 확인한다 */
    toulmin_spec *found = toulmin_find_spec(specs, n_specs, "ExpirySpec");
    if (found && found->name == tangostd_state_expiry_spec_spec_name) {
        expires_at = ((const tangostd_state_expiry_spec *)found)->expires_at;
    } else {
        toulmin_value *v = NULL;
        toulmin_error *err = toulmin_arg(ctx, specs, n_specs, "expires-at", TOULMIN_VALUE_TIME, &v);
        if (err) {
            *out_evidence = toulmin_value_error(err);
            return TOULMIN_OK;
        }
        expires_at = toulmin_value_as_time(v);
        toulmin_value_release(v);
    }
    if (tangostd__now() > expires_at) *out_verdict = 1;
    return TOULMIN_OK;
}
