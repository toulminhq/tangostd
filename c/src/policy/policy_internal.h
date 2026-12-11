#ifndef TANGOSTD_POLICY_INTERNAL_H
#define TANGOSTD_POLICY_INTERNAL_H

/* policy 패키지 안에서만 쓰는 함수(Go 비공개 함수 대응, 접두사 tangostd__policy_). */

#include <tangostd/policy.h>

#include <stdbool.h>
#include <stddef.h>

/* isNilValue: NULL·nil 값, 또는 데이터가 NULL인 PTR 값(형 있는 nil 포인터). */
bool tangostd__policy_is_nil_value(const toulmin_value *v);

/* scalarForm: 문자열은 그대로, 정수는 10진, 실수는 지수 없는 최단 10진.
   성공 시 true + *out(호출자 free, NUL 종료) + *out_len. nil·그 밖 형은 false(*out = NULL). */
bool tangostd__policy_scalar_form(const toulmin_value *v, char **out, size_t *out_len);

/* scalarArg: 필수 입력 name의 scalarForm. nil이면 ""(오류 없음). 빠지거나 문자열·수가 아니면 오류.
   성공 시 *out(호출자 free). 실패 시 *out = NULL. */
toulmin_error *tangostd__policy_scalar_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                           const char *name, char **out, size_t *out_len);

/* sameIP: 둘 다 IP면 Unmap 뒤 주소로, 아니면 글자로 비교한다. 빈 문자열은 무엇과도 같지 않다. */
bool tangostd__policy_same_ip(const char *a, const char *b);

/* specs.Find("<Name>").(*<Name>): 이름이 같은 첫 spec이 이 패키지의 그 형이면 그 구조체, 아니면 NULL. */
const tangostd_policy_header_spec  *tangostd__policy_find_header_spec(toulmin_spec *const *specs, size_t n);
const tangostd_policy_role_spec    *tangostd__policy_find_role_spec(toulmin_spec *const *specs, size_t n);
const tangostd_policy_ip_list_spec *tangostd__policy_find_ip_list_spec(toulmin_spec *const *specs, size_t n);

#endif /* TANGOSTD_POLICY_INTERNAL_H */
