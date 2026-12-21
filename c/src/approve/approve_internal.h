#ifndef TANGSTD_APPROVE_INTERNAL_H
#define TANGSTD_APPROVE_INTERNAL_H

/* approve 패키지 안에서만 쓰는 함수(Go의 비공개 함수 buildApproveContext, numArg 대응). */

#include <tangstd/approve.h>

/* buildApproveContext: req와 ac를 새 map_context(값 소멸자 tangine_value_release)에 담는다.
   ac == NULL이면 영값으로 본다. 할당 실패 시 NULL. 호출자가 tangine_map_context_destroy. */
tangine_context *tangstd__approve_build_context(const tangstd_approve_approval_request *req,
                                                 const tangstd_approve_approval_context *ac);

/* numArg: 필수 수 입력을 double로 읽는다(INT·FLOAT 허용, nil·그 밖의 형·NaN·무한은 오류). */
tangine_error *tangstd__approve_num_arg(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                         const char *name, double *out);

/* ApproverSpec·ThresholdSpec 형 단언: specs에서 이름이 같은 첫 spec이 그 형이면 돌려준다(아니면 NULL). */
const tangstd_approve_approver_spec  *tangstd__approve_find_approver_spec(tangine_spec *const *specs, size_t n);
const tangstd_approve_threshold_spec *tangstd__approve_find_threshold_spec(tangine_spec *const *specs, size_t n);

#endif /* TANGSTD_APPROVE_INTERNAL_H */
