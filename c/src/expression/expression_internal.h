#ifndef TANGOSTD_EXPRESSION_INTERNAL_H
#define TANGOSTD_EXPRESSION_INTERNAL_H

/* expression 패키지 안에서 함께 쓰는 비공개 함수(Go 비공개 함수 compare, decide, judge 등 대응).
   접두사 tangostd__expression_. 공개 헤더가 아니다(시험이 직접 부른다).
   값 인자는 모두 차용이다. NULL 값은 Go nil이다. */

#include <tangostd/expression.h>

#include <stdbool.h>
#include <stddef.h>

/* isNil: nil(NULL·NIL) 또는 형 있는 nil(데이터가 NULL인 PTR 값, Go의 nil 포인터 대응) */
bool tangostd__expression_is_nil(const toulmin_value *v);
/* isEmptyValue: nil, 길이 0인 목록·맵·바이트, 또는 %v 꼴이 ""인 값 */
bool tangostd__expression_is_empty_value(const toulmin_value *v);
/* compare: tango 비교 연산자. ok=false는 값 없음. 모르는 연산자는 false. */
bool tangostd__expression_compare(const char *op, const toulmin_value *lhs, bool ok, const toulmin_value *rhs);
/* compareNumeric: 양쪽 %v 꼴을 float64로 읽어 op로 비교. 읽히지 않거나 NaN·무한이면 false. */
bool tangostd__expression_compare_numeric(const char *op, const toulmin_value *lhs, const toulmin_value *rhs);
/* numbers: 양쪽 %v 꼴을 strconv.ParseFloat처럼 읽는다. 실패·NaN·무한이면 false와 0, 0. */
bool tangostd__expression_numbers(const toulmin_value *lhs, const toulmin_value *rhs, double *fv, double *tv);
/* numericOp: 기본은 "is at least"(>=). */
bool tangostd__expression_numeric_op(const char *op, double fv, double tv);
/* containsEqual: items(LIST 또는 NULL)의 원소 중 Equals 규칙으로 lhs와 같은 것이 있으면 true. */
bool tangostd__expression_contains_equal(const toulmin_value *lhs, const toulmin_value *items);
/* containsString: items에 want와 똑같은 항목이 있으면 true. */
bool tangostd__expression_contains_string(const char *const *items, size_t n, const char *want);
/* inCommaList: rhs를 쉼표로 나눠 앞뒤 공백을 뗀 비지 않은 항목 중 lhs와 같은 것이 있으면 true. */
bool tangostd__expression_in_comma_list(const char *lhs, const char *rhs);
/* isMember: "is in"의 판정(헤더의 tangostd_expression_is_in 설명 참고). */
bool tangostd__expression_is_member(const toulmin_value *lhs, bool ok, const toulmin_value *rhs);
/* strings.EqualFold 대응(UTF-8, 잘못된 바이트는 U+FFFD로 읽는다). */
bool tangostd__expression_equal_fold(const char *a, size_t na, const char *b, size_t nb);
/* decide: +1 또는 -1과 근거 Fact{Where:"value", Expected:"<op>"/"<op> <rhs>", Actual: lhs 또는 nil}.
   *out_evidence는 새 참조(호출자 release). */
double tangostd__expression_decide(const char *op, const toulmin_value *lhs, bool ok, const toulmin_value *rhs,
                                   bool has_rhs, bool negate, toulmin_value **out_evidence);
/* judge: value는 Specs.Get으로, rhs_name(NULL 또는 "" = 없음)은 OptArg[any]로 읽어 decide한다. */
double tangostd__expression_judge(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                  const char *op, const char *rhs_name, bool negate, toulmin_value **out_evidence);

#endif /* TANGOSTD_EXPRESSION_INTERNAL_H */
