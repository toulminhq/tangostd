#define _POSIX_C_SOURCE 200809L
#include <tangostd/state.h>

#include <stddef.h>

/* OwnerSpec.SpecName */
const char *tangostd_state_owner_spec_spec_name(const toulmin_spec *self) {
    (void)self;
    return "OwnerSpec";
}

/* OwnerSpec.Validate: 필수 필드가 없으므로 언제나 성공 */
toulmin_status tangostd_state_owner_spec_validate(const toulmin_spec *self) {
    (void)self;
    return TOULMIN_OK;
}

/* ExpirySpec.SpecName */
const char *tangostd_state_expiry_spec_spec_name(const toulmin_spec *self) {
    (void)self;
    return "ExpirySpec";
}

/* ExpirySpec.Validate: 검증은 문맥에 달려 있으므로 언제나 성공 */
toulmin_status tangostd_state_expiry_spec_validate(const toulmin_spec *self) {
    (void)self;
    return TOULMIN_OK;
}

tangostd_state_owner_spec *tangostd_state_owner_spec_init(tangostd_state_owner_spec *s) {
    if (!s) return NULL;
    s->base.name = tangostd_state_owner_spec_spec_name;
    s->base.validate = tangostd_state_owner_spec_validate;
    s->base.id = NULL;
    s->base.data = s;
    return s;
}

tangostd_state_expiry_spec *tangostd_state_expiry_spec_init(tangostd_state_expiry_spec *s, int64_t expires_at) {
    if (!s) return NULL;
    s->base.name = tangostd_state_expiry_spec_spec_name;
    s->base.validate = tangostd_state_expiry_spec_validate;
    s->base.id = NULL;
    s->base.data = s;
    s->expires_at = expires_at;
    return s;
}
