#ifndef TANGOSTD_APPROVE_INTERNAL_H
#define TANGOSTD_APPROVE_INTERNAL_H

/* approve 패키지 안에서만 쓰는 함수(Go의 비공개 함수 buildApproveContext, numArg 대응). */

#include <tangostd/approve.h>

/* buildApproveContext: req와 ac를 새 map_context(값 소멸자 toulmin_value_release)에 담는다.
   ac == NULL이면 영값으로 본다. 할당 실패 시 NULL. 호출자가 toulmin_map_context_destroy. */
toulmin_context *tangostd__approve_build_context(const tangostd_approve_approval_request *req,
                                                 const tangostd_approve_approval_context *ac);

/* numArg: 필수 수 입력을 double로 읽는다(INT·FLOAT 허용, nil·그 밖의 형·NaN·무한은 오류). */
toulmin_error *tangostd__approve_num_arg(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                         const char *name, double *out);

/* ApproverSpec·ThresholdSpec 형 단언: specs에서 이름이 같은 첫 spec이 그 형이면 돌려준다(아니면 NULL). */
const tangostd_approve_approver_spec  *tangostd__approve_find_approver_spec(toulmin_spec *const *specs, size_t n);
const tangostd_approve_threshold_spec *tangostd__approve_find_threshold_spec(toulmin_spec *const *specs, size_t n);

#endif /* TANGOSTD_APPROVE_INTERNAL_H */
