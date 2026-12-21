#define _POSIX_C_SOURCE 200809L
#include "feature_internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* RegionSpec / AttributeSpec / PercentageSpec 과 specOf.
   형은 name 함수 포인터로 가린다(Go 동적 형 비교 대응). 규칙 ID용 정체성은 Go ruleID처럼
   SpecName + json.Marshal(spec), 직렬화가 안 되면 %+v 꼴이다. */

static const char *region_name(const tangine_spec *s) { (void)s; return "RegionSpec"; }
static const char *attribute_name(const tangine_spec *s) { (void)s; return "AttributeSpec"; }
static const char *percentage_name(const tangine_spec *s) { (void)s; return "PercentageSpec"; }

static const char *region_id(const tangine_spec *s) { return ((const tangstd_feature_region_spec *)s->data)->id_; }
static const char *attribute_id(const tangine_spec *s) { return ((const tangstd_feature_attribute_spec *)s->data)->id_; }
static const char *percentage_id(const tangine_spec *s) { return ((const tangstd_feature_percentage_spec *)s->data)->id_; }

static tangine_status status_of(tangine_error *e) {
    tangine_status st = e ? TANGINE_ERR_INVALID_ARG : TANGINE_OK;
    tangine_error_free(e);
    return st;
}
static tangine_status region_validate(const tangine_spec *s) {
    return status_of(tangstd_feature_region_spec_validate(s->data));
}
static tangine_status attribute_validate(const tangine_spec *s) {
    return status_of(tangstd_feature_attribute_spec_validate(s->data));
}
static tangine_status percentage_validate(const tangine_spec *s) {
    return status_of(tangstd_feature_percentage_spec_validate(s->data));
}

/* SpecName + JSON(fields). 실패하면 SpecName + "&{" + %+v 필드 + "}". fields는 놓는다. */
static char *make_id(const char *spec_name, tangine_value *fields) {
    tangstd__buf b = {0};
    tangstd__buf_puts(&b, spec_name);
    if (!fields) { tangstd__buf_free(&b); return NULL; }
    size_t mark = b.len;
    tangine_error *err = tangstd__json_encode(&b, fields, NULL);
    if (err) {
        tangine_error_free(err);
        b.len = mark;
        if (b.data) b.data[mark] = '\0';
        tangstd__buf_puts(&b, "&{");
        for (size_t i = 0; i < tangine_value_len(fields); i++) {
            if (i) tangstd__buf_putc(&b, ' ');
            tangstd__buf_puts(&b, tangine_value_map_key_at(fields, i));
            tangstd__buf_putc(&b, ':');
            tangstd__fmt_v(&b, tangine_value_map_value_at(fields, i));
        }
        tangstd__buf_putc(&b, '}');
    }
    tangine_value_release(fields);
    return tangstd__buf_take(&b);
}

static tangine_value *fields1(const char *k, tangine_value *v) {
    tangine_value *m = tangine_value_map();
    if (!m || tangine_value_map_set(m, k, v) != TANGINE_OK) {
        if (!m) tangine_value_release(v);
        tangine_value_release(m);
        return NULL;
    }
    return m;
}

tangstd_feature_region_spec *tangstd_feature_region_spec_new(const char *region) {
    tangstd_feature_region_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base.name = region_name;
    s->base.validate = region_validate;
    s->base.id = region_id;
    s->base.data = s;
    s->region = strdup(region ? region : "");
    if (s->region) s->id_ = make_id("RegionSpec", fields1("Region", tangine_value_string(s->region)));
    if (!s->region || !s->id_) { tangstd_feature_region_spec_free(s); return NULL; }
    return s;
}

tangstd_feature_attribute_spec *tangstd_feature_attribute_spec_new(const char *key, tangine_value *value) {
    tangstd_feature_attribute_spec *s = calloc(1, sizeof *s);
    if (!s) { tangine_value_release(value); return NULL; }
    s->base.name = attribute_name;
    s->base.validate = attribute_validate;
    s->base.id = attribute_id;
    s->base.data = s;
    s->value = value;
    s->key = strdup(key ? key : "");
    if (s->key) {
        tangine_value *m = fields1("Key", tangine_value_string(s->key));
        if (m && tangine_value_map_set(m, "Value", tangine_value_retain(value)) != TANGINE_OK) {
            tangine_value_release(m);
            m = NULL;
        }
        s->id_ = make_id("AttributeSpec", m);
    }
    if (!s->key || !s->id_) { tangstd_feature_attribute_spec_free(s); return NULL; }
    return s;
}

tangstd_feature_percentage_spec *tangstd_feature_percentage_spec_new(double percentage) {
    tangstd_feature_percentage_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base.name = percentage_name;
    s->base.validate = percentage_validate;
    s->base.id = percentage_id;
    s->base.data = s;
    s->percentage = percentage;
    s->id_ = make_id("PercentageSpec", fields1("Percentage", tangine_value_float(percentage)));
    if (!s->id_) { tangstd_feature_percentage_spec_free(s); return NULL; }
    return s;
}

void tangstd_feature_region_spec_free(tangstd_feature_region_spec *s) {
    if (!s) return;
    free(s->region);
    free(s->id_);
    free(s);
}

void tangstd_feature_attribute_spec_free(tangstd_feature_attribute_spec *s) {
    if (!s) return;
    free(s->key);
    tangine_value_release(s->value);
    free(s->id_);
    free(s);
}

void tangstd_feature_percentage_spec_free(tangstd_feature_percentage_spec *s) {
    if (!s) return;
    free(s->id_);
    free(s);
}

const char *tangstd_feature_region_spec_spec_name(const tangstd_feature_region_spec *s) {
    (void)s;
    return "RegionSpec";
}
const char *tangstd_feature_attribute_spec_spec_name(const tangstd_feature_attribute_spec *s) {
    (void)s;
    return "AttributeSpec";
}
const char *tangstd_feature_percentage_spec_spec_name(const tangstd_feature_percentage_spec *s) {
    (void)s;
    return "PercentageSpec";
}

tangine_error *tangstd_feature_region_spec_validate(const tangstd_feature_region_spec *s) {
    if (!s || !s->region || s->region[0] == '\0') return tangine_errorf("RegionSpec: Region must not be empty");
    return NULL;
}

tangine_error *tangstd_feature_attribute_spec_validate(const tangstd_feature_attribute_spec *s) {
    if (!s || !s->key || s->key[0] == '\0') return tangine_errorf("AttributeSpec: Key must not be empty");
    return NULL;
}

tangine_error *tangstd_feature_percentage_spec_validate(const tangstd_feature_percentage_spec *s) {
    if (!s) return tangine_errorf("PercentageSpec: Percentage must be between 0 and 1, got %f", 0.0);
    double p = s->percentage;
    if (p < 0 || p > 1) {
        /* Go %f는 ±Inf를 "+Inf"/"-Inf"로 쓴다 */
        if (isinf(p)) return tangine_errorf("PercentageSpec: Percentage must be between 0 and 1, got %s", p > 0 ? "+Inf" : "-Inf");
        return tangine_errorf("PercentageSpec: Percentage must be between 0 and 1, got %f", p);
    }
    return NULL;
}

static tangine_spec *spec_of(tangine_spec *const *specs, size_t n, const char *(*name_fn)(const tangine_spec *)) {
    for (size_t i = 0; i < n; i++)
        if (specs[i] && specs[i]->name == name_fn) return specs[i];
    return NULL;
}

tangstd_feature_region_spec *tangstd__feature_region_spec_of(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = spec_of(specs, n, region_name);
    return s ? s->data : NULL;
}
tangstd_feature_attribute_spec *tangstd__feature_attribute_spec_of(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = spec_of(specs, n, attribute_name);
    return s ? s->data : NULL;
}
tangstd_feature_percentage_spec *tangstd__feature_percentage_spec_of(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = spec_of(specs, n, percentage_name);
    return s ? s->data : NULL;
}
