#define _POSIX_C_SOURCE 200809L
#include "feature_internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* RegionSpec / AttributeSpec / PercentageSpec 과 specOf.
   형은 name 함수 포인터로 가린다(Go 동적 형 비교 대응). 규칙 ID용 정체성은 Go ruleID처럼
   SpecName + json.Marshal(spec), 직렬화가 안 되면 %+v 꼴이다. */

static const char *region_name(const toulmin_spec *s) { (void)s; return "RegionSpec"; }
static const char *attribute_name(const toulmin_spec *s) { (void)s; return "AttributeSpec"; }
static const char *percentage_name(const toulmin_spec *s) { (void)s; return "PercentageSpec"; }

static const char *region_id(const toulmin_spec *s) { return ((const tangostd_feature_region_spec *)s->data)->id_; }
static const char *attribute_id(const toulmin_spec *s) { return ((const tangostd_feature_attribute_spec *)s->data)->id_; }
static const char *percentage_id(const toulmin_spec *s) { return ((const tangostd_feature_percentage_spec *)s->data)->id_; }

static toulmin_status status_of(toulmin_error *e) {
    toulmin_status st = e ? TOULMIN_ERR_INVALID_ARG : TOULMIN_OK;
    toulmin_error_free(e);
    return st;
}
static toulmin_status region_validate(const toulmin_spec *s) {
    return status_of(tangostd_feature_region_spec_validate(s->data));
}
static toulmin_status attribute_validate(const toulmin_spec *s) {
    return status_of(tangostd_feature_attribute_spec_validate(s->data));
}
static toulmin_status percentage_validate(const toulmin_spec *s) {
    return status_of(tangostd_feature_percentage_spec_validate(s->data));
}

/* SpecName + JSON(fields). 실패하면 SpecName + "&{" + %+v 필드 + "}". fields는 놓는다. */
static char *make_id(const char *spec_name, toulmin_value *fields) {
    tangostd__buf b = {0};
    tangostd__buf_puts(&b, spec_name);
    if (!fields) { tangostd__buf_free(&b); return NULL; }
    size_t mark = b.len;
    toulmin_error *err = tangostd__json_encode(&b, fields, NULL);
    if (err) {
        toulmin_error_free(err);
        b.len = mark;
        if (b.data) b.data[mark] = '\0';
        tangostd__buf_puts(&b, "&{");
        for (size_t i = 0; i < toulmin_value_len(fields); i++) {
            if (i) tangostd__buf_putc(&b, ' ');
            tangostd__buf_puts(&b, toulmin_value_map_key_at(fields, i));
            tangostd__buf_putc(&b, ':');
            tangostd__fmt_v(&b, toulmin_value_map_value_at(fields, i));
        }
        tangostd__buf_putc(&b, '}');
    }
    toulmin_value_release(fields);
    return tangostd__buf_take(&b);
}

static toulmin_value *fields1(const char *k, toulmin_value *v) {
    toulmin_value *m = toulmin_value_map();
    if (!m || toulmin_value_map_set(m, k, v) != TOULMIN_OK) {
        if (!m) toulmin_value_release(v);
        toulmin_value_release(m);
        return NULL;
    }
    return m;
}

tangostd_feature_region_spec *tangostd_feature_region_spec_new(const char *region) {
    tangostd_feature_region_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base.name = region_name;
    s->base.validate = region_validate;
    s->base.id = region_id;
    s->base.data = s;
    s->region = strdup(region ? region : "");
    if (s->region) s->id_ = make_id("RegionSpec", fields1("Region", toulmin_value_string(s->region)));
    if (!s->region || !s->id_) { tangostd_feature_region_spec_free(s); return NULL; }
    return s;
}

tangostd_feature_attribute_spec *tangostd_feature_attribute_spec_new(const char *key, toulmin_value *value) {
    tangostd_feature_attribute_spec *s = calloc(1, sizeof *s);
    if (!s) { toulmin_value_release(value); return NULL; }
    s->base.name = attribute_name;
    s->base.validate = attribute_validate;
    s->base.id = attribute_id;
    s->base.data = s;
    s->value = value;
    s->key = strdup(key ? key : "");
    if (s->key) {
        toulmin_value *m = fields1("Key", toulmin_value_string(s->key));
        if (m && toulmin_value_map_set(m, "Value", toulmin_value_retain(value)) != TOULMIN_OK) {
            toulmin_value_release(m);
            m = NULL;
        }
        s->id_ = make_id("AttributeSpec", m);
    }
    if (!s->key || !s->id_) { tangostd_feature_attribute_spec_free(s); return NULL; }
    return s;
}

tangostd_feature_percentage_spec *tangostd_feature_percentage_spec_new(double percentage) {
    tangostd_feature_percentage_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->base.name = percentage_name;
    s->base.validate = percentage_validate;
    s->base.id = percentage_id;
    s->base.data = s;
    s->percentage = percentage;
    s->id_ = make_id("PercentageSpec", fields1("Percentage", toulmin_value_float(percentage)));
    if (!s->id_) { tangostd_feature_percentage_spec_free(s); return NULL; }
    return s;
}

void tangostd_feature_region_spec_free(tangostd_feature_region_spec *s) {
    if (!s) return;
    free(s->region);
    free(s->id_);
    free(s);
}

void tangostd_feature_attribute_spec_free(tangostd_feature_attribute_spec *s) {
    if (!s) return;
    free(s->key);
    toulmin_value_release(s->value);
    free(s->id_);
    free(s);
}

void tangostd_feature_percentage_spec_free(tangostd_feature_percentage_spec *s) {
    if (!s) return;
    free(s->id_);
    free(s);
}

const char *tangostd_feature_region_spec_spec_name(const tangostd_feature_region_spec *s) {
    (void)s;
    return "RegionSpec";
}
const char *tangostd_feature_attribute_spec_spec_name(const tangostd_feature_attribute_spec *s) {
    (void)s;
    return "AttributeSpec";
}
const char *tangostd_feature_percentage_spec_spec_name(const tangostd_feature_percentage_spec *s) {
    (void)s;
    return "PercentageSpec";
}

toulmin_error *tangostd_feature_region_spec_validate(const tangostd_feature_region_spec *s) {
    if (!s || !s->region || s->region[0] == '\0') return toulmin_errorf("RegionSpec: Region must not be empty");
    return NULL;
}

toulmin_error *tangostd_feature_attribute_spec_validate(const tangostd_feature_attribute_spec *s) {
    if (!s || !s->key || s->key[0] == '\0') return toulmin_errorf("AttributeSpec: Key must not be empty");
    return NULL;
}

toulmin_error *tangostd_feature_percentage_spec_validate(const tangostd_feature_percentage_spec *s) {
    if (!s) return toulmin_errorf("PercentageSpec: Percentage must be between 0 and 1, got %f", 0.0);
    double p = s->percentage;
    if (p < 0 || p > 1) {
        /* Go %f는 ±Inf를 "+Inf"/"-Inf"로 쓴다 */
        if (isinf(p)) return toulmin_errorf("PercentageSpec: Percentage must be between 0 and 1, got %s", p > 0 ? "+Inf" : "-Inf");
        return toulmin_errorf("PercentageSpec: Percentage must be between 0 and 1, got %f", p);
    }
    return NULL;
}

static toulmin_spec *spec_of(toulmin_spec *const *specs, size_t n, const char *(*name_fn)(const toulmin_spec *)) {
    for (size_t i = 0; i < n; i++)
        if (specs[i] && specs[i]->name == name_fn) return specs[i];
    return NULL;
}

tangostd_feature_region_spec *tangostd__feature_region_spec_of(toulmin_spec *const *specs, size_t n) {
    toulmin_spec *s = spec_of(specs, n, region_name);
    return s ? s->data : NULL;
}
tangostd_feature_attribute_spec *tangostd__feature_attribute_spec_of(toulmin_spec *const *specs, size_t n) {
    toulmin_spec *s = spec_of(specs, n, attribute_name);
    return s ? s->data : NULL;
}
tangostd_feature_percentage_spec *tangostd__feature_percentage_spec_of(toulmin_spec *const *specs, size_t n) {
    toulmin_spec *s = spec_of(specs, n, percentage_name);
    return s ? s->data : NULL;
}
