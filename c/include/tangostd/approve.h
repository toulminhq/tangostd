#ifndef TANGOSTD_APPROVE_H
#define TANGOSTD_APPROVE_H

/* tangostd approve — Go github.com/toulminhq/tangobiz/go/approve 대응. 결재 규칙.

   Context 값 형 태그(toulmin_value_ptr의 type):
     "*approve.Budget"  — data는 tangostd_approve_budget *. data == NULL은 Go의 (*Budget)(nil).
     "approve.OrgTree"  — data는 tangostd_approve_org_tree *(인터페이스 vtable).
   rule이 내는 근거(*out_evidence)는 toulmin_value *다(입력 오류면 toulmin_value_error, 없으면 NULL).
   그래프에서 쓸 때는 toulmin_graph_set_evidence_destructor(g, toulmin_value_release)를 건다. */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TANGOSTD_APPROVE_BUDGET_TYPE   "*approve.Budget"
#define TANGOSTD_APPROVE_ORG_TREE_TYPE "approve.OrgTree"

/* Budget: 예산 정보 */
typedef struct tangostd_approve_budget {
    double remaining;
    bool   frozen;
} tangostd_approve_budget;

/* OrgTree: 조직 구조 인터페이스(Go interface → 함수 포인터 + self) */
typedef struct tangostd_approve_org_tree {
    void *self;
    bool (*is_direct_manager)(void *self, const char *approver_id, const char *requester_id);
    int  (*level)(void *self, const char *user_id);
} tangostd_approve_org_tree;

/* ApproverSpec: 결재자 rule의 타입 Spec. base를 첫 멤버로 두어 toulmin_rule_with(r, &s.base)로 붙인다.
   init이 base vtable(name "ApproverSpec", validate, id)을 채우고 role을 복사하며 규칙 ID용 정체성
   문자열(Go ruleID와 같은 'ApproverSpec{"Role":…,"Level":…}')을 만든다. clear가 그 둘을 놓는다.
   붙인 그래프가 살아 있는 동안 spec을 놓지 않는다. */
typedef struct tangostd_approve_approver_spec {
    toulmin_spec base;
    char        *role;   /* Role: HasApprovalRole이 맞출 역할(소유) */
    int          level;  /* Level: IsAboveLevel의 최소 레벨 */
    char        *id;     /* 정체성 문자열(소유) */
} tangostd_approve_approver_spec;

/* role == NULL은 "". 할당 실패 시 TOULMIN_ERR_NOMEM. */
toulmin_status tangostd_approve_approver_spec_init(tangostd_approve_approver_spec *s, const char *role, int level);
void           tangostd_approve_approver_spec_clear(tangostd_approve_approver_spec *s);
/* SpecName: 언제나 "ApproverSpec" */
const char    *tangostd_approve_approver_spec_spec_name(const tangostd_approve_approver_spec *s);
/* Validate: 언제나 NULL(문제없음) */
toulmin_error *tangostd_approve_approver_spec_validate(const tangostd_approve_approver_spec *s);

/* ThresholdSpec: 금액 임계값 타입 Spec(IsSmallAmount의 Max). init/clear 규약은 ApproverSpec과 같다. */
typedef struct tangostd_approve_threshold_spec {
    toulmin_spec base;
    double       max;   /* Max */
    char        *id;    /* 정체성 문자열(소유) */
} tangostd_approve_threshold_spec;

toulmin_status tangostd_approve_threshold_spec_init(tangostd_approve_threshold_spec *s, double max);
void           tangostd_approve_threshold_spec_clear(tangostd_approve_threshold_spec *s);
/* SpecName: 언제나 "ThresholdSpec" */
const char    *tangostd_approve_threshold_spec_spec_name(const tangostd_approve_threshold_spec *s);
/* Validate: max <= 0이면 "ThresholdSpec: max must be positive" 오류(호출자 toulmin_error_free). */
toulmin_error *tangostd_approve_threshold_spec_validate(const tangostd_approve_threshold_spec *s);

/* ApprovalRequest: 승인 요청. 모든 포인터는 차용(NULL 문자열은 "", metadata NULL은 nil 맵). */
typedef struct tangostd_approve_approval_request {
    double         amount;
    const char    *category;
    const char    *requester_id;
    const char    *description;
    toulmin_value *metadata;   /* map[string]any */
} tangostd_approve_approval_request;

/* ApprovalContext: 단계별 승인 판정 사실. 모든 포인터는 차용(평가하는 동안 살아 있어야 한다).
   approver NULL은 nil, budget NULL은 (*Budget)(nil), org_tree NULL은 nil, metadata NULL은 nil 맵. */
typedef struct tangostd_approve_approval_context {
    toulmin_value                   *approver;
    const char                      *approver_id;
    const char                      *approver_role;
    int                              approver_level;
    tangostd_approve_budget         *budget;
    const tangostd_approve_org_tree *org_tree;
    toulmin_value                   *metadata;   /* map[string]any */
} tangostd_approve_approval_context;

/* --- rule (Funcs). 모두 +1 또는 -1을 내고, 입력 오류면 -1과 오류 근거. --- */
/* in: approver-role string, role string(ApproverSpec가 붙어 있으면 그 Role) */
toulmin_status tangostd_approve_has_approval_role(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: approver-level int64, level int64(ApproverSpec가 붙어 있으면 그 Level). INT·FLOAT 허용, NaN·무한은 오류 */
toulmin_status tangostd_approve_is_above_level(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);
/* in: budget "*Budget" */
toulmin_status tangostd_approve_is_budget_frozen(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence);
/* in: org-tree OrgTree, approver-id string, requester-id string */
toulmin_status tangostd_approve_is_direct_manager(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: amount float64, max float64(ThresholdSpec가 붙어 있으면 그 Max) */
toulmin_status tangostd_approve_is_small_amount(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* in: amount float64, budget "*Budget" */
toulmin_status tangostd_approve_is_under_budget(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* in: request-metadata map[string]any — ["urgent"]이 true면 +1 */
toulmin_status tangostd_approve_is_urgent(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence);

extern const toulmin_registry tangostd_approve_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_APPROVE_H */
