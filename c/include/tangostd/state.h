#ifndef TANGOSTD_STATE_H
#define TANGOSTD_STATE_H

/* tangostd state — Go github.com/toulminhq/tangostd/go/state 대응.
   전이마다 toulmin 그래프를 하나 두고(예외는 공격 간선), Machine이 판정하고 Mermaid 그림을 만든다.

   규칙(rule)은 고정 ctx 키를 읽지 않는다. 모든 런타임 사실은 이름 있는 입력(InSpec: ctx 경로나 리터럴)이다.
   근거(*out_evidence)는 NULL(nil) 또는 입력 오류를 담은 toulmin_value(TOULMIN_VALUE_ERROR)이고,
   호출자(또는 toulmin_graph_set_evidence_destructor(g, toulmin_value_release)를 건 그래프)가 놓는다.

   값 비교(IsOwner, IsCurrentState): 입력은 문자열 또는 수(INT, FLOAT)이고 값이 같으면 같다.
   int64 5 = "5". "05", "5.0", "5e0"은 5가 아니다. nil이나 빈 값은 맞지 않는다(-1, 근거 nil).
   그 밖의 형(bool, 목록, 맵, 시각 등)은 입력 형 오류다.

   Can/CanTrace가 ctx에 채우는 키: from, to, event(TransitionRequest), currentState, user, resource,
   metadata, userID, resourceOwnerID(TransitionContext). */

#include <toulmin/toulmin.h>

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- Spec 형 --- */

/* OwnerSpec: 기준 없는 데이터 전용 spec(IsOwner가 받지만 읽지 않는다).
   base를 첫 멤버로 품는다. tangostd_state_owner_spec_init으로 base를 채운 뒤 &s.base를 With에 넘긴다. */
typedef struct tangostd_state_owner_spec {
    toulmin_spec base;
} tangostd_state_owner_spec;

/* ExpirySpec: IsExpired의 기준 expires-at(유닉스 나노초, UTC). 입력 expires-at보다 우선한다. */
typedef struct tangostd_state_expiry_spec {
    toulmin_spec base;
    int64_t      expires_at;   /* ExpiresAt (unix nano) */
} tangostd_state_expiry_spec;

/* Go 복합 리터럴 &OwnerSpec{} / &ExpirySpec{ExpiresAt: t} 대응: base vtable을 채운다. s를 돌려준다. */
tangostd_state_owner_spec  *tangostd_state_owner_spec_init(tangostd_state_owner_spec *s);
tangostd_state_expiry_spec *tangostd_state_expiry_spec_init(tangostd_state_expiry_spec *s, int64_t expires_at);

/* SpecName / Validate (spec vtable 꼴). SpecName은 "OwnerSpec" / "ExpirySpec", Validate는 언제나 TOULMIN_OK. */
const char    *tangostd_state_owner_spec_spec_name(const toulmin_spec *self);
toulmin_status tangostd_state_owner_spec_validate(const toulmin_spec *self);
const char    *tangostd_state_expiry_spec_spec_name(const toulmin_spec *self);
toulmin_status tangostd_state_expiry_spec_validate(const toulmin_spec *self);

/* --- rule (Funcs) --- */

/* IsCurrentState — in: from any, current-state any. current-state == from(값 비교)이면 +1, 아니면 -1.
   빠진 입력이나 문자열·수가 아닌 값은 -1 + 입력 오류 근거. */
toulmin_status tangostd_state_is_current_state(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);
/* IsExpired — in: expires-at time.Time(또는 ExpirySpec, 이쪽이 우선). 지금이 expires-at보다 뒤면 +1, 아니면 -1.
   ExpirySpec이 없고 입력이 빠지거나 형이 다르면 -1 + 입력 오류 근거. */
toulmin_status tangostd_state_is_expired(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                         void *user_data, double *out_verdict, void **out_evidence);
/* IsOwner — in: user-id any, resource-owner-id any. 값이 같으면 +1, 아니면 -1. OwnerSpec은 받지만 읽지 않는다. */
toulmin_status tangostd_state_is_owner(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                       void *user_data, double *out_verdict, void **out_evidence);

extern const toulmin_registry tangostd_state_funcs;

/* --- 전이 요청 / 문맥 (모두 차용, NULL 문자열은 "", NULL 값은 nil) --- */

typedef struct tangostd_state_transition_request {
    const char *from;
    const char *to;
    const char *event;
} tangostd_state_transition_request;

typedef struct tangostd_state_transition_context {
    const char    *current_state;
    toulmin_value *user;               /* any */
    toulmin_value *resource;           /* any */
    toulmin_value *metadata;           /* map[string]any */
    const char    *user_id;
    const char    *resource_owner_id;
} tangostd_state_transition_context;

/* --- TraceResult --- */
/* 전이 판정 결과 + 근거. trace의 이름 문자열은 그래프 소유(그래프가 결과보다 오래 살아야 한다).
   tangostd_state_trace_result_free로 놓는다(내부 평가 결과와 ctx도 함께 놓는다). */
typedef struct tangostd_state_trace_result {
    double                     verdict;
    char                      *from;     /* 소유 */
    char                      *to;       /* 소유 */
    char                      *event;    /* 소유 */
    const toulmin_trace_entry *trace;    /* 차용(이 결과 소유) — 비었으면 NULL */
    size_t                     n_trace;
    void                      *priv_;    /* 내부(평가 결과·ctx) */
} tangostd_state_trace_result;

void tangostd_state_trace_result_free(tangostd_state_trace_result *r);

/* --- Machine --- */
typedef struct tangostd_state_machine tangostd_state_machine;  /* opaque */

/* NewMachine. 할당 실패 시 NULL. tangostd_state_machine_free로 놓는다(그래프는 놓지 않는다). */
tangostd_state_machine *tangostd_state_new_machine(void);
void                    tangostd_state_machine_free(tangostd_state_machine *m);

/* Add: from:event 키로 전이 그래프를 등록한다(같은 키는 덮어쓰고 순서는 덧붙인다 — Go와 같음).
   문자열은 복사하고 g는 차용한다(Machine보다 오래 살아야 한다).
   g에는 toulmin_graph_set_evidence_destructor(g, toulmin_value_release)를 걸어 두어야 근거가 새지 않는다.
   할당 실패 시 TOULMIN_ERR_NOMEM(Go는 실패하지 않는다). */
toulmin_status tangostd_state_machine_add(tangostd_state_machine *m, const char *from, const char *event,
                                          const char *to, toulmin_graph *g);

/* Can: 전이 가능 여부. *out_verdict에 활성 결과의 최소 verdict(결과가 없으면 -1).
   등록되지 않은 전이("no transition registered for <from>:<event>")나 평가 오류는 오류 + *out_verdict = -1.
   오류는 호출자가 toulmin_error_free로 놓는다. */
toulmin_error *tangostd_state_machine_can(tangostd_state_machine *m, const tangostd_state_transition_request *req,
                                          const tangostd_state_transition_context *tctx, double *out_verdict);

/* CanTrace: 판정 + trace. 성공 시 *out(호출자가 tangostd_state_trace_result_free). 오류면 *out = NULL. */
toulmin_error *tangostd_state_machine_can_trace(tangostd_state_machine *m, const tangostd_state_transition_request *req,
                                                const tangostd_state_transition_context *tctx,
                                                tangostd_state_trace_result **out);

/* Mermaid: "stateDiagram-v2\n" + 등록 순서마다 "    <from> --> <to> : <event>\n". 호출자 free. 할당 실패 시 NULL. */
char *tangostd_state_machine_mermaid(const tangostd_state_machine *m);

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_STATE_H */
