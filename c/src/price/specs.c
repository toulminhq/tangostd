#define _POSIX_C_SOURCE 200809L
#include "price_internal.h"

#include <inttypes.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#include "../internal/internal.h"

/* JSON 수(Go encoding/json float64 출력) */
static void put_json_float(tangstd__buf *b, double f) {
    tangine_value *v = tangine_value_float(f);
    tangine_error *e = v ? tangstd__json_encode(b, v, NULL) : NULL;
    if (!v) b->failed = true;
    if (e) { b->failed = true; tangine_error_free(e); }
    tangine_value_release(v);
}

static void put_discount_json(tangstd__buf *b, const tangstd_price_discount_spec *s) {
    if (!s) { tangstd__buf_puts(b, "null"); return; }
    tangstd__buf_puts(b, "{\"Name\":");
    tangstd__json_string(b, s->name, strlen(s->name));
    tangstd__buf_puts(b, ",\"Rate\":");
    put_json_float(b, s->rate);
    tangstd__buf_puts(b, ",\"Fixed\":");
    put_json_float(b, s->fixed);
    tangstd__buf_puts(b, ",\"Min\":");
    put_json_float(b, s->min);
    tangstd__buf_puts(b, ",\"Max\":");
    put_json_float(b, s->max);
    tangstd__buf_puts(b, "}");
}

/* 정체성 문자열을 다시 만든다. 내용이 같으면 이전 버퍼를 그대로 둔다(같은 spec을 두 번 붙여도
   앞서 돌려준 포인터가 살아 있게). 실패하면 이전 값(없으면 spec 이름). */
static const char *refresh_id(char **slot, tangstd__buf *b, const char *fallback) {
    char *s = tangstd__buf_take(b);
    if (!s) return *slot ? *slot : fallback;
    if (*slot && strcmp(*slot, s) == 0) { free(s); return *slot; }
    free(*slot);
    *slot = s;
    return s;
}

/* --- DiscountSpec --- */

static const char *discount_name(const tangine_spec *s) { (void)s; return "DiscountSpec"; }

static tangine_status discount_validate(const tangine_spec *s) {
    tangine_error *e = tangstd_price_discount_spec_validate(s->data);
    if (!e) return TANGINE_OK;
    tangine_error_free(e);
    return TANGINE_ERR_INVALID_ARG;
}

static const char *discount_id(const tangine_spec *s) {
    tangstd_price_discount_spec *d = s->data;
    tangstd__buf b = {0};
    tangstd__buf_puts(&b, "DiscountSpec");
    put_discount_json(&b, d);
    return refresh_id(&d->id_, &b, "DiscountSpec");
}

tangstd_price_discount_spec *tangstd_price_discount_spec_new(const char *name, double rate, double fixed,
                                                               double min, double max) {
    tangstd_price_discount_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->name = strdup(name ? name : "");
    if (!s->name) { free(s); return NULL; }
    s->rate = rate;
    s->fixed = fixed;
    s->min = min;
    s->max = max;
    s->base.name = discount_name;
    s->base.validate = discount_validate;
    s->base.id = discount_id;
    s->base.data = s;
    return s;
}

void tangstd_price_discount_spec_free(tangstd_price_discount_spec *s) {
    if (!s) return;
    free(s->name);
    free(s->id_);
    free(s);
}

const char *tangstd_price_discount_spec_spec_name(const tangstd_price_discount_spec *s) {
    (void)s;
    return "DiscountSpec";
}

tangine_error *tangstd_price_discount_spec_validate(const tangstd_price_discount_spec *s) {
    if (!s || !isfinite(s->rate) || !isfinite(s->fixed) || !isfinite(s->min) || !isfinite(s->max))
        return tangine_errorf("invalid discount");
    if (s->rate < 0 || s->rate > 1)
        return tangine_errorf("DiscountSpec: Rate must be between 0 and 1, got %f", s->rate);
    if (s->fixed < 0)
        return tangine_errorf("DiscountSpec: Fixed must be non-negative, got %f", s->fixed);
    return NULL;
}

tangstd_price_discount_spec *tangstd__price_find_discount_spec(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = tangine_find_spec(specs, n, "DiscountSpec");
    return s && s->name == discount_name ? s->data : NULL;
}

tangine_value *tangstd__price_discount_evidence(const tangstd_price_discount_spec *db) {
    if (!db) return NULL;
    return tangine_value_ptr(TANGSTD_PRICE_DISCOUNT_SPEC_TYPE, (void *)db, NULL);
}

/* --- MemberSpec --- */

static const char *member_name(const tangine_spec *s) { (void)s; return "MemberSpec"; }

static tangine_status member_validate(const tangine_spec *s) {
    tangine_error *e = tangstd_price_member_spec_validate(s->data);
    if (!e) return TANGINE_OK;
    tangine_error_free(e);
    return TANGINE_ERR_INVALID_ARG;
}

static const char *member_id(const tangine_spec *s) {
    tangstd_price_member_spec *m = s->data;
    tangstd__buf b = {0};
    tangstd__buf_puts(&b, "MemberSpec{\"Level\":");
    tangstd__json_string(&b, m->level, strlen(m->level));
    tangstd__buf_puts(&b, ",\"Discount\":");
    put_discount_json(&b, m->discount);
    tangstd__buf_puts(&b, "}");
    return refresh_id(&m->id_, &b, "MemberSpec");
}

tangstd_price_member_spec *tangstd_price_member_spec_new(const char *level, tangstd_price_discount_spec *discount) {
    tangstd_price_member_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->level = strdup(level ? level : "");
    if (!s->level) { free(s); return NULL; }
    s->discount = discount;
    s->base.name = member_name;
    s->base.validate = member_validate;
    s->base.id = member_id;
    s->base.data = s;
    return s;
}

void tangstd_price_member_spec_free(tangstd_price_member_spec *s) {
    if (!s) return;
    free(s->level);
    free(s->id_);
    free(s);
}

const char *tangstd_price_member_spec_spec_name(const tangstd_price_member_spec *s) {
    (void)s;
    return "MemberSpec";
}

tangine_error *tangstd_price_member_spec_validate(const tangstd_price_member_spec *s) {
    if (s->level[0] == '\0') return tangine_errorf("MemberSpec: Level must not be empty");
    return NULL;
}

tangstd_price_member_spec *tangstd__price_find_member_spec(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = tangine_find_spec(specs, n, "MemberSpec");
    return s && s->name == member_name ? s->data : NULL;
}

/* --- BulkOrderSpec --- */

static const char *bulk_name(const tangine_spec *s) { (void)s; return "BulkOrderSpec"; }

static tangine_status bulk_validate(const tangine_spec *s) {
    tangine_error *e = tangstd_price_bulk_order_spec_validate(s->data);
    if (!e) return TANGINE_OK;
    tangine_error_free(e);
    return TANGINE_ERR_INVALID_ARG;
}

static const char *bulk_id(const tangine_spec *s) {
    tangstd_price_bulk_order_spec *b0 = s->data;
    tangstd__buf b = {0};
    tangstd__buf_printf(&b, "BulkOrderSpec{\"MinQuantity\":%" PRId64 "}", b0->min_quantity);
    return refresh_id(&b0->id_, &b, "BulkOrderSpec");
}

tangstd_price_bulk_order_spec *tangstd_price_bulk_order_spec_new(int64_t min_quantity) {
    tangstd_price_bulk_order_spec *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->min_quantity = min_quantity;
    s->base.name = bulk_name;
    s->base.validate = bulk_validate;
    s->base.id = bulk_id;
    s->base.data = s;
    return s;
}

void tangstd_price_bulk_order_spec_free(tangstd_price_bulk_order_spec *s) {
    if (!s) return;
    free(s->id_);
    free(s);
}

const char *tangstd_price_bulk_order_spec_spec_name(const tangstd_price_bulk_order_spec *s) {
    (void)s;
    return "BulkOrderSpec";
}

tangine_error *tangstd_price_bulk_order_spec_validate(const tangstd_price_bulk_order_spec *s) {
    if (s->min_quantity <= 0)
        return tangine_errorf("BulkOrderSpec: MinQuantity must be positive, got %" PRId64, s->min_quantity);
    return NULL;
}

tangstd_price_bulk_order_spec *tangstd__price_find_bulk_order_spec(tangine_spec *const *specs, size_t n) {
    tangine_spec *s = tangine_find_spec(specs, n, "BulkOrderSpec");
    return s && s->name == bulk_name ? s->data : NULL;
}
