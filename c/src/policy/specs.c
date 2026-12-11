#define _POSIX_C_SOURCE 200809L
#include "policy_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* HeaderSpec / RoleSpec / IPListSpec / OwnerSpec. base.data는 구조체 자신을 가리키고,
   base.name 함수 포인터로 종류를 가린다(Go 형 단언 대응). */

static const char *header_name(const toulmin_spec *s) { (void)s; return "HeaderSpec"; }
static const char *role_name(const toulmin_spec *s) { (void)s; return "RoleSpec"; }
static const char *ip_list_name(const toulmin_spec *s) { (void)s; return "IPListSpec"; }
static const char *owner_name(const toulmin_spec *s) { (void)s; return "OwnerSpec"; }

static const char *header_id(const toulmin_spec *s) { return ((const tangostd_policy_header_spec *)s->data)->id_; }
static const char *role_id(const toulmin_spec *s) { return ((const tangostd_policy_role_spec *)s->data)->id_; }
static const char *ip_list_id(const toulmin_spec *s) { return ((const tangostd_policy_ip_list_spec *)s->data)->id_; }
static const char *owner_id(const toulmin_spec *s) { (void)s; return "OwnerSpec{}"; }

static toulmin_status status_of(toulmin_error *e) {
    toulmin_status st = e ? TOULMIN_ERR_INVALID_ARG : TOULMIN_OK;
    toulmin_error_free(e);
    return st;
}
static toulmin_status header_validate(const toulmin_spec *s) {
    return status_of(tangostd_policy_header_spec_validate(s->data));
}
static toulmin_status role_validate(const toulmin_spec *s) {
    return status_of(tangostd_policy_role_spec_validate(s->data));
}
static toulmin_status ip_list_validate(const toulmin_spec *s) {
    return status_of(tangostd_policy_ip_list_spec_validate(s->data));
}
static toulmin_status owner_validate(const toulmin_spec *s) { (void)s; return TOULMIN_OK; }

static char *dup_or_empty(const char *s) { return strdup(s ? s : ""); }

/* SpecName + `{"Field":"value"}` (Go ruleID의 json.Marshal 꼴) */
static char *one_field_id(const char *spec_name, const char *field, const char *value) {
    tangostd__buf b = {0};
    tangostd__buf_printf(&b, "%s{\"%s\":", spec_name, field);
    tangostd__json_string(&b, value, strlen(value));
    tangostd__buf_putc(&b, '}');
    return tangostd__buf_take(&b);
}

tangostd_policy_header_spec *tangostd_policy_new_header_spec(const char *header) {
    tangostd_policy_header_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base = (toulmin_spec){header_name, header_validate, header_id, s};
    s->header = dup_or_empty(header);
    s->id_ = s->header ? one_field_id("HeaderSpec", "Header", s->header) : NULL;
    if (!s->id_) { tangostd_policy_spec_free(&s->base); return NULL; }
    return s;
}

tangostd_policy_role_spec *tangostd_policy_new_role_spec(const char *role) {
    tangostd_policy_role_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base = (toulmin_spec){role_name, role_validate, role_id, s};
    s->role = dup_or_empty(role);
    s->id_ = s->role ? one_field_id("RoleSpec", "Role", s->role) : NULL;
    if (!s->id_) { tangostd_policy_spec_free(&s->base); return NULL; }
    return s;
}

static char *ip_list_make_id(const tangostd_policy_ip_list_spec *s) {
    tangostd__buf b = {0};
    tangostd__buf_puts(&b, "IPListSpec{\"Purpose\":");
    tangostd__json_string(&b, s->purpose, strlen(s->purpose));
    tangostd__buf_puts(&b, ",\"List\":");
    if (!s->list) {
        tangostd__buf_puts(&b, "null");
    } else {
        tangostd__buf_putc(&b, '[');
        for (size_t i = 0; i < s->n_list; i++) {
            if (i) tangostd__buf_putc(&b, ',');
            tangostd__json_string(&b, s->list[i], strlen(s->list[i]));
        }
        tangostd__buf_putc(&b, ']');
    }
    tangostd__buf_putc(&b, '}');
    return tangostd__buf_take(&b);
}

tangostd_policy_ip_list_spec *tangostd_policy_new_ip_list_spec(const char *purpose, const char *const *items, size_t n) {
    tangostd_policy_ip_list_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base = (toulmin_spec){ip_list_name, ip_list_validate, ip_list_id, s};
    s->purpose = dup_or_empty(purpose);
    bool ok = s->purpose != NULL;
    if (ok && items) {
        s->list = calloc(n ? n : 1, sizeof *s->list);
        ok = s->list != NULL;
        for (size_t i = 0; ok && i < n; i++) {
            s->list[i] = dup_or_empty(items[i]);
            ok = s->list[i] != NULL;
            s->n_list = i + 1;
        }
    }
    if (ok) s->id_ = ip_list_make_id(s);
    if (!s->id_) { tangostd_policy_spec_free(&s->base); return NULL; }
    return s;
}

tangostd_policy_owner_spec *tangostd_policy_new_owner_spec(void) {
    tangostd_policy_owner_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base = (toulmin_spec){owner_name, owner_validate, owner_id, s};
    return s;
}

void tangostd_policy_spec_free(toulmin_spec *s) {
    if (!s) return;
    if (s->name == header_name) {
        tangostd_policy_header_spec *x = s->data;
        free(x->header);
        free(x->id_);
        free(x);
    } else if (s->name == role_name) {
        tangostd_policy_role_spec *x = s->data;
        free(x->role);
        free(x->id_);
        free(x);
    } else if (s->name == ip_list_name) {
        tangostd_policy_ip_list_spec *x = s->data;
        free(x->purpose);
        tangostd__free_strv(x->list, x->n_list);
        free(x->id_);
        free(x);
    } else if (s->name == owner_name) {
        free(s->data);
    }
}

const char *tangostd_policy_header_spec_spec_name(const tangostd_policy_header_spec *s) { (void)s; return "HeaderSpec"; }
const char *tangostd_policy_role_spec_spec_name(const tangostd_policy_role_spec *s) { (void)s; return "RoleSpec"; }
const char *tangostd_policy_ip_list_spec_spec_name(const tangostd_policy_ip_list_spec *s) { (void)s; return "IPListSpec"; }
const char *tangostd_policy_owner_spec_spec_name(const tangostd_policy_owner_spec *s) { (void)s; return "OwnerSpec"; }

toulmin_error *tangostd_policy_header_spec_validate(const tangostd_policy_header_spec *s) {
    if (!s->header || s->header[0] == '\0') return toulmin_errorf("HeaderSpec: header is required");
    return NULL;
}
toulmin_error *tangostd_policy_role_spec_validate(const tangostd_policy_role_spec *s) {
    if (!s->role || s->role[0] == '\0') return toulmin_errorf("RoleSpec: Role is required");
    return NULL;
}
toulmin_error *tangostd_policy_ip_list_spec_validate(const tangostd_policy_ip_list_spec *s) {
    if (!s->purpose || s->purpose[0] == '\0') return toulmin_errorf("IPListSpec: Purpose is required");
    return NULL;
}
toulmin_error *tangostd_policy_owner_spec_validate(const tangostd_policy_owner_spec *s) {
    (void)s;
    return NULL;
}

const tangostd_policy_header_spec *tangostd__policy_find_header_spec(toulmin_spec *const *specs, size_t n) {
    toulmin_spec *s = toulmin_find_spec(specs, n, "HeaderSpec");
    return s && s->name == header_name ? s->data : NULL;
}
const tangostd_policy_role_spec *tangostd__policy_find_role_spec(toulmin_spec *const *specs, size_t n) {
    toulmin_spec *s = toulmin_find_spec(specs, n, "RoleSpec");
    return s && s->name == role_name ? s->data : NULL;
}
const tangostd_policy_ip_list_spec *tangostd__policy_find_ip_list_spec(toulmin_spec *const *specs, size_t n) {
    toulmin_spec *s = toulmin_find_spec(specs, n, "IPListSpec");
    return s && s->name == ip_list_name ? s->data : NULL;
}
