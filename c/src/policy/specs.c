#define _POSIX_C_SOURCE 200809L
#include "policy_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* HeaderSpec / RoleSpec / IPListSpec / OwnerSpec. base.data는 구조체 자신을 가리키고,
   base.name 함수 포인터로 종류를 가린다(Go 형 단언 대응). */

static const char *header_name(const tangine_spec *s) { (void)s; return "HeaderSpec"; }
static const char *role_name(const tangine_spec *s) { (void)s; return "RoleSpec"; }
static const char *ip_list_name(const tangine_spec *s) { (void)s; return "IPListSpec"; }
static const char *owner_name(const tangine_spec *s) { (void)s; return "OwnerSpec"; }

static const char *header_id(const tangine_spec *s) { return ((const tangstd_policy_header_spec *)s->data)->id_; }
static const char *role_id(const tangine_spec *s) { return ((const tangstd_policy_role_spec *)s->data)->id_; }
static const char *ip_list_id(const tangine_spec *s) { return ((const tangstd_policy_ip_list_spec *)s->data)->id_; }
static const char *owner_id(const tangine_spec *s) { (void)s; return "OwnerSpec{}"; }

static tangine_status status_of(tangine_error *e) {
    tangine_status st = e ? TANGINE_ERR_INVALID_ARG : TANGINE_OK;
    tangine_error_free(e);
    return st;
}
static tangine_status header_validate(const tangine_spec *s) {
    return status_of(tangstd_policy_header_spec_validate(s->data));
}
static tangine_status role_validate(const tangine_spec *s) {
    return status_of(tangstd_policy_role_spec_validate(s->data));
}
static tangine_status ip_list_validate(const tangine_spec *s) {
    return status_of(tangstd_policy_ip_list_spec_validate(s->data));
}
static tangine_status owner_validate(const tangine_spec *s) { (void)s; return TANGINE_OK; }

static char *dup_or_empty(const char *s) { return strdup(s ? s : ""); }

/* SpecName + `{"Field":"value"}` (Go ruleID의 json.Marshal 꼴) */
static char *one_field_id(const char *spec_name, const char *field, const char *value) {
    tangstd__buf b = {0};
    tangstd__buf_printf(&b, "%s{\"%s\":", spec_name, field);
    tangstd__json_string(&b, value, strlen(value));
    tangstd__buf_putc(&b, '}');
    return tangstd__buf_take(&b);
}

tangstd_policy_header_spec *tangstd_policy_new_header_spec(const char *header) {
    tangstd_policy_header_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base = (tangine_spec){header_name, header_validate, header_id, s};
    s->header = dup_or_empty(header);
    s->id_ = s->header ? one_field_id("HeaderSpec", "Header", s->header) : NULL;
    if (!s->id_) { tangstd_policy_spec_free(&s->base); return NULL; }
    return s;
}

tangstd_policy_role_spec *tangstd_policy_new_role_spec(const char *role) {
    tangstd_policy_role_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base = (tangine_spec){role_name, role_validate, role_id, s};
    s->role = dup_or_empty(role);
    s->id_ = s->role ? one_field_id("RoleSpec", "Role", s->role) : NULL;
    if (!s->id_) { tangstd_policy_spec_free(&s->base); return NULL; }
    return s;
}

static char *ip_list_make_id(const tangstd_policy_ip_list_spec *s) {
    tangstd__buf b = {0};
    tangstd__buf_puts(&b, "IPListSpec{\"Purpose\":");
    tangstd__json_string(&b, s->purpose, strlen(s->purpose));
    tangstd__buf_puts(&b, ",\"List\":");
    if (!s->list) {
        tangstd__buf_puts(&b, "null");
    } else {
        tangstd__buf_putc(&b, '[');
        for (size_t i = 0; i < s->n_list; i++) {
            if (i) tangstd__buf_putc(&b, ',');
            tangstd__json_string(&b, s->list[i], strlen(s->list[i]));
        }
        tangstd__buf_putc(&b, ']');
    }
    tangstd__buf_putc(&b, '}');
    return tangstd__buf_take(&b);
}

tangstd_policy_ip_list_spec *tangstd_policy_new_ip_list_spec(const char *purpose, const char *const *items, size_t n) {
    tangstd_policy_ip_list_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base = (tangine_spec){ip_list_name, ip_list_validate, ip_list_id, s};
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
    if (!s->id_) { tangstd_policy_spec_free(&s->base); return NULL; }
    return s;
}

tangstd_policy_owner_spec *tangstd_policy_new_owner_spec(void) {
    tangstd_policy_owner_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base = (tangine_spec){owner_name, owner_validate, owner_id, s};
    return s;
}

void tangstd_policy_spec_free(tangine_spec *s) {
    if (!s) return;
    if (s->name == header_name) {
        tangstd_policy_header_spec *x = s->data;
        free(x->header);
        free(x->id_);
        free(x);
    } else if (s->name == role_name) {
        tangstd_policy_role_spec *x = s->data;
        free(x->role);
        free(x->id_);
        free(x);
    } else if (s->name == ip_list_name) {
        tangstd_policy_ip_list_spec *x = s->data;
        free(x->purpose);
        tangstd__free_strv(x->list, x->n_list);
        free(x->id_);
        free(x);
    } else if (s->name == owner_name) {
        free(s->data);
    }
}

const char *tangstd_policy_header_spec_spec_name(const tangstd_policy_header_spec *s) { (void)s; return "HeaderSpec"; }
const char *tangstd_policy_role_spec_spec_name(const tangstd_policy_role_spec *s) { (void)s; return "RoleSpec"; }
const char *tangstd_policy_ip_list_spec_spec_name(const tangstd_policy_ip_list_spec *s) { (void)s; return "IPListSpec"; }
const char *tangstd_policy_owner_spec_spec_name(const tangstd_policy_owner_spec *s) { (void)s; return "OwnerSpec"; }

tangine_error *tangstd_policy_header_spec_validate(const tangstd_policy_header_spec *s) {
    if (!s->header || s->header[0] == '\0') return tangine_errorf("HeaderSpec: header is required");
    return NULL;
}
tangine_error *tangstd_policy_role_spec_validate(const tangstd_policy_role_spec *s) {
    if (!s->role || s->role[0] == '\0') return tangine_errorf("RoleSpec: Role is required");
    return NULL;
}
tangine_error *tangstd_policy_ip_list_spec_validate(const tangstd_policy_ip_list_spec *s) {
    if (!s->purpose || s->purpose[0] == '\0') return tangine_errorf("IPListSpec: Purpose is required");
    return NULL;
}
tangine_error *tangstd_policy_owner_spec_validate(const tangstd_policy_owner_spec *s) {
    (void)s;
    return NULL;
}

const tangstd_policy_header_spec *tangstd__policy_find_header_spec(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = tangine_find_spec(specs, n, "HeaderSpec");
    return s && s->name == header_name ? s->data : NULL;
}
const tangstd_policy_role_spec *tangstd__policy_find_role_spec(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = tangine_find_spec(specs, n, "RoleSpec");
    return s && s->name == role_name ? s->data : NULL;
}
const tangstd_policy_ip_list_spec *tangstd__policy_find_ip_list_spec(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = tangine_find_spec(specs, n, "IPListSpec");
    return s && s->name == ip_list_name ? s->data : NULL;
}
