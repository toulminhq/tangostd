#define _POSIX_C_SOURCE 200809L
#include "expression_internal.h"

#include <stdlib.h>
#include <string.h>

#include "../internal/internal.h"

/* 형 태그: tangine.StringListSpec을 값으로 넣을 때(Go %T와 같다) */
#define STRING_LIST_TYPE "tangine.StringListSpec"

/* fmt.Sprintf("%v", v): 새 문자열(호출자 free)과 길이. 할당 실패 시 NULL. */
static char *sprint_v(const tangine_value *v, size_t *out_len) {
    tangstd__buf b = {0};
    tangstd__fmt_v(&b, v);
    size_t len = b.len;
    char *s = tangstd__buf_take(&b);
    *out_len = s ? len : 0;
    return s;
}

bool tangstd__expression_is_nil(const tangine_value *v) {
    if (tangine_value_is_nil(v)) return true;
    return tangine_value_kind_of(v) == TANGINE_VALUE_PTR && tangine_value_ptr_data(v) == NULL;
}

bool tangstd__expression_is_empty_value(const tangine_value *v) {
    if (tangstd__expression_is_nil(v)) return true;
    switch (tangine_value_kind_of(v)) {
    case TANGINE_VALUE_LIST:
    case TANGINE_VALUE_MAP:
    case TANGINE_VALUE_BYTES:   /* []byte도 슬라이스다 */
        return tangine_value_len(v) == 0;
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
static bool equal_v(const tangine_value *lhs, const tangine_value *rhs, bool fold) {
    if (tangstd__expression_is_nil(lhs) || tangstd__expression_is_nil(rhs)) return false;
    size_t na, nb;
    char *a = sprint_v(lhs, &na);
    char *b = sprint_v(rhs, &nb);
    bool eq = false;
    if (a && b) {
        if (fold) eq = tangstd__expression_equal_fold(a, na, b, nb);
        else eq = na == nb && memcmp(a, b, na) == 0;
    }
    free(a);
    free(b);
    return eq;
}

bool tangstd__expression_compare(const char *op, const tangine_value *lhs, bool ok, const tangine_value *rhs) {
    if (strcmp(op, "is empty") == 0) return !ok || tangstd__expression_is_empty_value(lhs);
    if (strcmp(op, "is not empty") == 0) return ok && !tangstd__expression_is_empty_value(lhs);
    if (strcmp(op, "equals") == 0) return ok && equal_v(lhs, rhs, false);
    if (strcmp(op, "equals ignoring case") == 0) return ok && equal_v(lhs, rhs, true);
    if (strcmp(op, "is in") == 0) return tangstd__expression_is_member(lhs, ok, rhs);
    if (strcmp(op, "is greater than") == 0 || strcmp(op, "is less than") == 0 ||
        strcmp(op, "is at most") == 0 || strcmp(op, "is at least") == 0)
        return ok && tangstd__expression_compare_numeric(op, lhs, rhs);
    return false;
}

bool tangstd__expression_compare_numeric(const char *op, const tangine_value *lhs, const tangine_value *rhs) {
    double fv, tv;
    if (!tangstd__expression_numbers(lhs, rhs, &fv, &tv)) return false;
    return tangstd__expression_numeric_op(op, fv, tv);
}

bool tangstd__expression_numeric_op(const char *op, double fv, double tv) {
    if (strcmp(op, "is greater than") == 0) return fv > tv;
    if (strcmp(op, "is less than") == 0) return fv < tv;
    if (strcmp(op, "is at most") == 0) return fv <= tv;
    return fv >= tv;
}

bool tangstd__expression_contains_equal(const tangine_value *lhs, const tangine_value *items) {
    if (tangine_value_kind_of(items) != TANGINE_VALUE_LIST) return false;
    for (size_t i = 0; i < tangine_value_len(items); i++)
        if (tangstd__expression_compare("equals", lhs, true, tangine_value_list_at(items, i))) return true;
    return false;
}

bool tangstd__expression_contains_string(const char *const *items, size_t n, const char *want) {
    for (size_t i = 0; i < n; i++)
        if (items[i] && strcmp(items[i], want) == 0) return true;
    return false;
}

/* strings.TrimSpace의 ASCII 공백(\t \n \v \f \r 공백) 판정 */
static bool is_space(unsigned char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

bool tangstd__expression_in_comma_list(const char *lhs, const char *rhs) {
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

bool tangstd__expression_is_member(const tangine_value *lhs, bool ok, const tangine_value *rhs) {
    if (!ok || tangstd__expression_is_nil(lhs)) return false;
    /* StringList()를 가진 값(tangine.StringListSpec): 항목과 exact match */
    if (tangine_value_kind_of(rhs) == TANGINE_VALUE_PTR && tangine_value_ptr_data(rhs) != NULL &&
        strcmp(tangine_value_ptr_type(rhs), STRING_LIST_TYPE) == 0) {
        size_t cnt;
        const char *const *items = tangine_string_list_spec_items(tangine_value_ptr_data(rhs), &cnt);
        if (items) {
            size_t len;
            char *s = sprint_v(lhs, &len);
            bool found = s && tangstd__expression_contains_string(items, cnt, s);
            free(s);
            return found;
        }
    }
    if (tangine_value_kind_of(rhs) == TANGINE_VALUE_LIST) return tangstd__expression_contains_equal(lhs, rhs);
    size_t na, nb;
    char *a = sprint_v(lhs, &na);
    char *b = sprint_v(rhs, &nb);
    bool found = a && b && tangstd__expression_in_comma_list(a, b);
    free(a);
    free(b);
    return found;
}

double tangstd__expression_decide(const char *op, const tangine_value *lhs, bool ok, const tangine_value *rhs,
                                   bool has_rhs, bool negate, tangine_value **out_evidence) {
    bool b = tangstd__expression_compare(op, lhs, ok, rhs) != negate;
    tangine_value *expected;
    if (has_rhs) {
        tangstd__buf buf = {0};
        tangstd__buf_puts(&buf, op);
        tangstd__buf_putc(&buf, ' ');
        tangstd__fmt_v(&buf, rhs);
        size_t len = buf.len;
        char *s = tangstd__buf_take(&buf);
        expected = s ? tangine_value_string_n(s, len) : tangine_value_string(op);
        free(s);
    } else {
        expected = tangine_value_string(op);
    }
    tangine_value *actual = ok ? tangine_value_retain((tangine_value *)lhs) : NULL;
    *out_evidence = tangine_fact(tangine_value_string("value"), expected, actual);
    return b ? 1 : -1;
}

double tangstd__expression_judge(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                  const char *op, const char *rhs_name, bool negate, tangine_value **out_evidence) {
    tangine_value *lhs = NULL, *rhs = NULL;
    bool ok = tangine_specs_get(ctx, specs, n_specs, "value", &lhs);
    bool has_rhs = rhs_name && rhs_name[0] != '\0';
    if (has_rhs) {
        /* 입력을 any로 읽으므로 형 오류는 없다 */
        tangine_error *e = tangine_opt_arg(ctx, specs, n_specs, rhs_name, TANGINE_VALUE_ANY, &rhs);
        tangine_error_free(e);
    }
    double v = tangstd__expression_decide(op, lhs, ok, rhs, has_rhs, negate, out_evidence);
    tangine_value_release(lhs);
    tangine_value_release(rhs);
    return v;
}
