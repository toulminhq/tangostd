#ifndef TANGSTD_APPROVE_H
#define TANGSTD_APPROVE_H

/* tangstd approve — Go github.com/tangine/tangbiz/go/pkg/approve 대응. 결재 규칙.

   Context 값 형 태그(tangine_value_ptr의 type):
     "*approve.Budget"  — data는 tangstd_approve_budget *. data == NULL은 Go의 (*Budget)(nil).
     "approve.OrgTree"  — data는 tangstd_approve_org_tree *(인터페이스 vtable).
   rule이 내는 근거(*out_evidence)는 tangine_value *다(입력 오류면 tangine_value_error, 없으면 NULL).
   그래프에서 쓸 때는 tangine_graph_set_evidence_destructor(g, tangine_value_release)를 건다. */

#include <tangine/tangine.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TANGSTD_APPROVE_BUDGET_TYPE   "*approve.Budget"
#define TANGSTD_APPROVE_ORG_TREE_TYPE "approve.OrgTree"

/* Budget: 예산 정보 */
typedef struct tangstd_approve_budget {
    double remaining;
    bool   frozen;
} tangstd_approve_budget;

/* OrgTree: 조직 구조 인터페이스(Go interface → 함수 포인터 + self) */
typedef struct tangstd_approve_org_tree {
    void *self;
    bool (*is_direct_manager)(void *self, const char *approver_id, const char *requester_id);
    int  (*level)(void *self, const char *user_id);
} tangstd_approve_org_tree;

/* ApproverSpec: 결재자 rule의 타입 Spec. base를 첫 멤버로 두어 tangine_rule_with(r, &s.base)로 붙인다.
   init이 base vtable(name "ApproverSpec", validate, id)을 채우고 role을 복사하며 규칙 ID용 정체성
   문자열(Go ruleID와 같은 'ApproverSpec{"Role":…,"Level":…}')을 만든다. clear가 그 둘을 놓는다.
   붙인 그래프가 살아 있는 동안 spec을 놓지 않는다. */
typedef struct tangstd_approve_approver_spec {
    tangine_spec base;
    char        *role;   /* Role: HasApprovalRole이 맞출 역할(소유) */
    int          level;  /* Level: IsAboveLevel의 최소 레벨 */
    char        *id;     /* 정체성 문자열(소유) */
} tangstd_approve_approver_spec;

/* role == NULL은 "". 할당 실패 시 TANGINE_ERR_NOMEM. */
tangine_status tangstd_approve_approver_spec_init(tangstd_approve_approver_spec *s, const char *role, int level);
void           tangstd_approve_approver_spec_clear(tangstd_approve_approver_spec *s);
/* SpecName: 언제나 "ApproverSpec" */
const char    *tangstd_approve_approver_spec_spec_name(const tangstd_approve_approver_spec *s);
/* Validate: 언제나 NULL(문제없음) */
tangine_error *tangstd_approve_approver_spec_validate(const tangstd_approve_approver_spec *s);

/* ThresholdSpec: 금액 임계값 타입 Spec(IsSmallAmount의 Max). init/clear 규약은 ApproverSpec과 같다. */
typedef struct tangstd_approve_threshold_spec {
    tangine_spec base;
    double       max;   /* Max */
    char        *id;    /* 정체성 문자열(소유) */
} tangstd_approve_threshold_spec;

tangine_status tangstd_approve_threshold_spec_init(tangstd_approve_threshold_spec *s, double max);
void           tangstd_approve_threshold_spec_clear(tangstd_approve_threshold_spec *s);
/* SpecName: 언제나 "ThresholdSpec" */
const char    *tangstd_approve_threshold_spec_spec_name(const tangstd_approve_threshold_spec *s);
/* Validate: max <= 0이면 "ThresholdSpec: max must be positive" 오류(호출자 tangine_error_free). */
tangine_error *tangstd_approve_threshold_spec_validate(const tangstd_approve_threshold_spec *s);

/* ApprovalRequest: 승인 요청. 모든 포인터는 차용(NULL 문자열은 "", metadata NULL은 nil 맵). */
typedef struct tangstd_approve_approval_request {
    double         amount;
    const char    *category;
    const char    *requester_id;
    const char    *description;
    tangine_value *metadata;   /* map[string]any */
} tangstd_approve_approval_request;

/* ApprovalContext: 단계별 승인 판정 사실. 모든 포인터는 차용(평가하는 동안 살아 있어야 한다).
   approver NULL은 nil, budget NULL은 (*Budget)(nil), org_tree NULL은 nil, metadata NULL은 nil 맵. */
typedef struct tangstd_approve_approval_context {
    tangine_value                   *approver;
    const char                      *approver_id;
    const char                      *approver_role;
    int                              approver_level;
    tangstd_approve_budget         *budget;
    const tangstd_approve_org_tree *org_tree;
    tangine_value                   *metadata;   /* map[string]any */
} tangstd_approve_approval_context;

/* --- rule (Funcs). 모두 +1 또는 -1을 내고, 입력 오류면 -1과 오류 근거. --- */
/* in: approver-role string, role string(ApproverSpec가 붙어 있으면 그 Role) */
tangine_status tangstd_approve_has_approval_role(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: approver-level int64, level int64(ApproverSpec가 붙어 있으면 그 Level). INT·FLOAT 허용, NaN·무한은 오류 */
tangine_status tangstd_approve_is_above_level(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);
/* in: budget "*Budget" */
tangine_status tangstd_approve_is_budget_frozen(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                 void *user_data, double *out_verdict, void **out_evidence);
/* in: org-tree OrgTree, approver-id string, requester-id string */
tangine_status tangstd_approve_is_direct_manager(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: amount float64, max float64(ThresholdSpec가 붙어 있으면 그 Max) */
tangine_status tangstd_approve_is_small_amount(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* in: amount float64, budget "*Budget" */
tangine_status tangstd_approve_is_under_budget(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* in: request-metadata map[string]any — ["urgent"]이 true면 +1 */
tangine_status tangstd_approve_is_urgent(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence);

extern const tangine_registry tangstd_approve_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_APPROVE_H */
