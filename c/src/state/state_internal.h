#ifndef TANGSTD_STATE_INTERNAL_H
#define TANGSTD_STATE_INTERNAL_H

/* state 패키지 안에서만 쓰는 형·함수(공개 헤더 아님, 접두사 tangstd__state_). 시험도 읽는다. */

#include <tangstd/state.h>

#include <stdbool.h>

/* buildStateContext: 새 map_context(값 소멸자 tangine_value_release). 할당 실패 시 NULL.
   호출자가 tangine_map_context_destroy로 놓는다. */
tangine_context *tangstd__state_build_state_context(const tangstd_state_transition_request *req,
                                                     const tangstd_state_transition_context *tc);

/* scalarForm: 문자열은 그대로, 정수는 10진, 실수는 지수 없는 10진('f', 최단). *out은 새 문자열(호출자 free).
   nil·그 밖의 형은 false(*out = NULL). 할당 실패도 false. */
bool tangstd__state_scalar_form(const tangine_value *v, char **out);

/* scalarArg: 필수 입력 name을 scalarForm으로 읽는다. nil은 ""(새 문자열). 빠진 입력이나
   문자열·수가 아닌 값은 오류(*out = NULL). */
tangine_error *tangstd__state_scalar_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          const char *name, char **out);

#endif /* TANGSTD_STATE_INTERNAL_H */
