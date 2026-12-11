#define _POSIX_C_SOURCE 200809L
#include "expression_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* 형 태그: toulmin.StringListSpec을 값으로 넣을 때(Go %T와 같다) */
#define STRING_LIST_TYPE "toulmin.StringListSpec"

/* fmt.Sprintf("%v", v): 새 문자열(호출자 free)과 길이. 할당 실패 시 NULL. */
static char *sprint_v(const toulmin_value *v, size_t *out_len) {
    tangostd__buf b = {0};
    tangostd__fmt_v(&b, v);
    size_t len = b.len;
    char *s = tangostd__buf_take(&b);
    *out_len = s ? len : 0;
    return s;
}

bool tangostd__expression_is_nil(const toulmin_value *v) {
    if (toulmin_value_is_nil(v)) return true;
    return toulmin_value_kind_of(v) == TOULMIN_VALUE_PTR && toulmin_value_ptr_data(v) == NULL;
}

bool tangostd__expression_is_empty_value(const toulmin_value *v) {
    if (tangostd__expression_is_nil(v)) return true;
    switch (toulmin_value_kind_of(v)) {
    case TOULMIN_VALUE_LIST:
    case TOULMIN_VALUE_MAP:
    case TOULMIN_VALUE_BYTES:   /* []byte도 슬라이스다 */
        return toulmin_value_len(v) == 0;
    default: {
        size_t n;
        char *s = sprint_v(v, &n);
        bool empty = s && n == 0;
        free(s);
        return empty;
    }
    }
}

/* equals / equals ignoring case: 양쪽 nil이 아니고 %v 꼴이 같다 */
static bool equal_v(const toulmin_value *lhs, const toulmin_value *rhs, bool fold) {
    if (tangostd__expression_is_nil(lhs) || tangostd__expression_is_nil(rhs)) return false;
    size_t na, nb;
    char *a = sprint_v(lhs, &na);
    char *b = sprint_v(rhs, &nb);
    bool eq = false;
    if (a && b) {
        if (fold) eq = tangostd__expression_equal_fold(a, na, b, nb);
        else eq = na == nb && memcmp(a, b, na) == 0;
    }
    free(a);
    free(b);
    return eq;
}

bool tangostd__expression_compare(const char *op, const toulmin_value *lhs, bool ok, const toulmin_value *rhs) {
    if (strcmp(op, "is empty") == 0) return !ok || tangostd__expression_is_empty_value(lhs);
    if (strcmp(op, "is not empty") == 0) return ok && !tangostd__expression_is_empty_value(lhs);
    if (strcmp(op, "equals") == 0) return ok && equal_v(lhs, rhs, false);
    if (strcmp(op, "equals ignoring case") == 0) return ok && equal_v(lhs, rhs, true);
    if (strcmp(op, "is in") == 0) return tangostd__expression_is_member(lhs, ok, rhs);
    if (strcmp(op, "is greater than") == 0 || strcmp(op, "is less than") == 0 ||
        strcmp(op, "is at most") == 0 || strcmp(op, "is at least") == 0)
        return ok && tangostd__expression_compare_numeric(op, lhs, rhs);
    return false;
}

bool tangostd__expression_compare_numeric(const char *op, const toulmin_value *lhs, const toulmin_value *rhs) {
    double fv, tv;
    if (!tangostd__expression_numbers(lhs, rhs, &fv, &tv)) return false;
    return tangostd__expression_numeric_op(op, fv, tv);
}

bool tangostd__expression_numeric_op(const char *op, double fv, double tv) {
    if (strcmp(op, "is greater than") == 0) return fv > tv;
    if (strcmp(op, "is less than") == 0) return fv < tv;
    if (strcmp(op, "is at most") == 0) return fv <= tv;
    return fv >= tv;
}

bool tangostd__expression_contains_equal(const toulmin_value *lhs, const toulmin_value *items) {
    if (toulmin_value_kind_of(items) != TOULMIN_VALUE_LIST) return false;
    for (size_t i = 0; i < toulmin_value_len(items); i++)
        if (tangostd__expression_compare("equals", lhs, true, toulmin_value_list_at(items, i))) return true;
    return false;
}

bool tangostd__expression_contains_string(const char *const *items, size_t n, const char *want) {
    for (size_t i = 0; i < n; i++)
        if (items[i] && strcmp(items[i], want) == 0) return true;
    return false;
}

/* strings.TrimSpace의 ASCII 공백(\t \n \v \f \r 공백) 판정 */
static bool is_space(unsigned char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

bool tangostd__expression_in_comma_list(const char *lhs, const char *rhs) {
    size_t nl = strlen(lhs);
    const char *p = rhs;
    for (;;) {
        const char *end = strchr(p, ',');
        if (!end) end = p + strlen(p);
        const char *s = p, *e = end;
        while (s < e && is_space((unsigned char)*s)) s++;
        while (e > s && is_space((unsigned char)e[-1])) e--;
        if (e > s && (size_t)(e - s) == nl && memcmp(s, lhs, nl) == 0) return true;
        if (*end == '\0') return false;
        p = end + 1;
    }
}

bool tangostd__expression_is_member(const toulmin_value *lhs, bool ok, const toulmin_value *rhs) {
    if (!ok || tangostd__expression_is_nil(lhs)) return false;
    /* StringList()를 가진 값(toulmin.StringListSpec): 항목과 exact match */
    if (toulmin_value_kind_of(rhs) == TOULMIN_VALUE_PTR && toulmin_value_ptr_data(rhs) != NULL &&
        strcmp(toulmin_value_ptr_type(rhs), STRING_LIST_TYPE) == 0) {
        size_t cnt;
        const char *const *items = toulmin_string_list_spec_items(toulmin_value_ptr_data(rhs), &cnt);
        if (items) {
            size_t len;
            char *s = sprint_v(lhs, &len);
            bool found = s && tangostd__expression_contains_string(items, cnt, s);
            free(s);
            return found;
        }
    }
    if (toulmin_value_kind_of(rhs) == TOULMIN_VALUE_LIST) return tangostd__expression_contains_equal(lhs, rhs);
    size_t na, nb;
    char *a = sprint_v(lhs, &na);
    char *b = sprint_v(rhs, &nb);
    bool found = a && b && tangostd__expression_in_comma_list(a, b);
    free(a);
    free(b);
    return found;
}

double tangostd__expression_decide(const char *op, const toulmin_value *lhs, bool ok, const toulmin_value *rhs,
                                   bool has_rhs, bool negate, toulmin_value **out_evidence) {
    bool b = tangostd__expression_compare(op, lhs, ok, rhs) != negate;
    toulmin_value *expected;
    if (has_rhs) {
        tangostd__buf buf = {0};
        tangostd__buf_puts(&buf, op);
        tangostd__buf_putc(&buf, ' ');
        tangostd__fmt_v(&buf, rhs);
        size_t len = buf.len;
        char *s = tangostd__buf_take(&buf);
        expected = s ? toulmin_value_string_n(s, len) : toulmin_value_string(op);
        free(s);
    } else {
        expected = toulmin_value_string(op);
    }
    toulmin_value *actual = ok ? toulmin_value_retain((toulmin_value *)lhs) : NULL;
    *out_evidence = toulmin_fact(toulmin_value_string("value"), expected, actual);
    return b ? 1 : -1;
}

double tangostd__expression_judge(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                  const char *op, const char *rhs_name, bool negate, toulmin_value **out_evidence) {
    toulmin_value *lhs = NULL, *rhs = NULL;
    bool ok = toulmin_specs_get(ctx, specs, n_specs, "value", &lhs);
    bool has_rhs = rhs_name && rhs_name[0] != '\0';
    if (has_rhs) {
        /* 입력을 any로 읽으므로 형 오류는 없다 */
        toulmin_error *e = toulmin_opt_arg(ctx, specs, n_specs, rhs_name, TOULMIN_VALUE_ANY, &rhs);
        toulmin_error_free(e);
    }
    double v = tangostd__expression_decide(op, lhs, ok, rhs, has_rhs, negate, out_evidence);
    toulmin_value_release(lhs);
    toulmin_value_release(rhs);
    return v;
}
