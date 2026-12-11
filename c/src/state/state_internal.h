#ifndef TANGOSTD_STATE_INTERNAL_H
#define TANGOSTD_STATE_INTERNAL_H

/* state 패키지 안에서만 쓰는 형·함수(공개 헤더 아님, 접두사 tangostd__state_). 시험도 읽는다. */

#include <tangostd/state.h>

#include <stdbool.h>

/* transition: 등록된 전이의 메타데이터 */
typedef struct tangostd__state_transition {
    char          *key;    /* "from:event" */
    char          *from;
    char          *event;
    char          *to;
    toulmin_graph *graph;  /* 차용 */
} tangostd__state_transition;

struct tangostd_state_machine {
    tangostd__state_transition *transitions;  /* 키마다 하나(덮어쓰기) */
    size_t                      n_transitions, cap_transitions;
    size_t                     *order;        /* Mermaid용 삽입 순서(transitions 색인) */
    size_t                      n_order, cap_order;
};

/* buildStateContext: 새 map_context(값 소멸자 toulmin_value_release). 할당 실패 시 NULL.
   호출자가 toulmin_map_context_destroy로 놓는다. */
toulmin_context *tangostd__state_build_state_context(const tangostd_state_transition_request *req,
                                                     const tangostd_state_transition_context *tc);

/* scalarForm: 문자열은 그대로, 정수는 10진, 실수는 지수 없는 10진('f', 최단). *out은 새 문자열(호출자 free).
   nil·그 밖의 형은 false(*out = NULL). 할당 실패도 false. */
bool tangostd__state_scalar_form(const toulmin_value *v, char **out);

/* scalarArg: 필수 입력 name을 scalarForm으로 읽는다. nil은 ""(새 문자열). 빠진 입력이나
   문자열·수가 아닌 값은 오류(*out = NULL). */
toulmin_error *tangostd__state_scalar_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          const char *name, char **out);

#endif /* TANGOSTD_STATE_INTERNAL_H */
