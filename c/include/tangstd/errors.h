#ifndef TANGSTD_ERRORS_H
#define TANGSTD_ERRORS_H

/* tangstd errors — Go github.com/tangine/tangstd/go/pkg/errors 대응.
   ServiceError는 tangine_error를 첫 멤버로 품는다. base.type == TANGSTD_SERVICE_ERROR_TYPE,
   base.message == Message(Error()), base.cause == Cause(Unwrap()).
   errors.As는 tangine_error_as(err, TANGSTD_SERVICE_ERROR_TYPE)로 한다.
   소유: 받은 쪽이 tangine_error_free(&se->base)로 해제한다(details·cause도 함께 놓는다). */

#include <tangine/tangine.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TANGSTD_SERVICE_ERROR_TYPE "*errors.ServiceError"

typedef struct tangstd_service_error {
    tangine_error  base;     /* Message = base.message, Cause = base.cause */
    int            status;   /* HTTP status */
    char          *code;     /* 기계용 코드(소유, "" 가능) */
    tangine_value *details;  /* map[string]any(소유, NULL = nil) */
} tangstd_service_error;

/* New: 원인 없는 ServiceError. 할당 실패 시 NULL. */
tangstd_service_error *tangstd_errors_new(int status, const char *code, const char *message);
/* Wrap: cause를 가져간다(NULL 가능). */
tangstd_service_error *tangstd_errors_wrap(int status, const char *code, const char *message, tangine_error *cause);
/* WithDetails: details를 가져가 붙이고 err를 돌려준다(이전 details는 놓는다). err가 NULL이면 details를 놓고 NULL. */
tangstd_service_error *tangstd_errors_with_details(tangstd_service_error *err, tangine_value *details);
/* errors.As 도우미: err 사슬에서 ServiceError를 찾는다(차용). 없으면 NULL. */
tangstd_service_error *tangstd_errors_as_service_error(tangine_error *err);

/* do: Response — in: code int64, message string. 언제나 오류를 돌려준다(ServiceError 또는 입력 오류). */
tangine_error *tangstd_errors_response(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data);

extern const tangine_registry tangstd_errors_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_ERRORS_H */
