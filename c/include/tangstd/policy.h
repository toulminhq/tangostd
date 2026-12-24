#ifndef TANGSTD_POLICY_H
#define TANGSTD_POLICY_H

/* tangstd policy — Go github.com/tangine/tangstd/go/pkg/policy 대응.
   규칙(IsAuthenticated, IsInRole, IsOwner, IsIPInList, IsRateLimited, HasHeader), 형 있는 Spec
   (HeaderSpec, RoleSpec, IPListSpec, OwnerSpec), RateLimiter 인터페이스를 옮겼다.
   Guard·GuardDebug(net/http 미들웨어)와 그것만 쓰는 ContextFunc·RequestContext는 옮기지 않았다.

   값 규약(Go any 대응):
   - user: 아무 값. NULL·nil 값, 그리고 데이터가 NULL인 PTR 값(Go의 형 있는 nil 포인터)은 nil이다.
   - user-id·resource-owner·user-role·role: 문자열(json.Number도 문자열로 넣는다)·정수·실수가 값으로 같으면 같다
     (int64 5 = "5"). 그 밖의 형은 입력 형 오류다.
   - headers: 값이 모두 문자열인 MAP(map[string]string).
   - list: 항목이 모두 문자열인 LIST([]string).
   - rate-limiter: tangine_value_ptr(TANGSTD_POLICY_RATE_LIMITER_TYPE, tangstd_policy_rate_limiter *, dtor).

   규칙 근거: 입력 오류면 tangine_value_error(err)를 *out_evidence에 넘기고(호출자가 tangine_value_release),
   그 밖에는 NULL이다. 규칙은 언제나 TANGINE_OK를 돌려준다. */

#include <tangine/tangine.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- RateLimiter: Go interface { IsLimited(key string) bool } --- */
#define TANGSTD_POLICY_RATE_LIMITER_TYPE "policy.RateLimiter"

typedef struct tangstd_policy_rate_limiter {
    bool (*is_limited)(void *self, const char *key);
    void *self;
} tangstd_policy_rate_limiter;

/* --- 형 있는 Spec ---
   각 구조체는 tangine_spec을 첫 멤버로 품는다: tangine_rule_with(r, &s->base)나 specs 배열에 &s->base를 넣는다.
   base.name()은 Go SpecName()과 같은 "HeaderSpec" 등을 돌려주고, base.id()는 Go 규칙 ID와 같은
   SpecName + JSON(예 `IPListSpec{"Purpose":"blocklist","List":["1.2.3.4"]}`)을 돌려준다.
   생성자는 인자 문자열을 복사한다(NULL은 ""). 할당 실패 시 NULL. 만든 뒤 필드는 읽기만 한다(ID가 생성 때 정해진다).
   해제는 tangstd_policy_spec_free(&s->base). */

/* HeaderSpec{Header} — HasHeader의 header 기준 */
typedef struct tangstd_policy_header_spec {
    tangine_spec base;
    char        *header;
    char        *id_;      /* 내부: 규칙 ID용 정체성 문자열 */
} tangstd_policy_header_spec;

/* RoleSpec{Role} — IsInRole의 role 기준 */
typedef struct tangstd_policy_role_spec {
    tangine_spec base;
    char        *role;
    char        *id_;
} tangstd_policy_role_spec;

/* IPListSpec{Purpose, List} — IsIPInList의 list 기준. list == NULL이면 Go nil 슬라이스. */
typedef struct tangstd_policy_ip_list_spec {
    tangine_spec base;
    char        *purpose;
    char       **list;
    size_t       n_list;
    char        *id_;
} tangstd_policy_ip_list_spec;

/* OwnerSpec{} — 기준 없음(IsOwner가 받되 읽지 않는다) */
typedef struct tangstd_policy_owner_spec {
    tangine_spec base;
} tangstd_policy_owner_spec;

tangstd_policy_header_spec  *tangstd_policy_new_header_spec(const char *header);
tangstd_policy_role_spec    *tangstd_policy_new_role_spec(const char *role);
/* items == NULL이면 List는 nil(JSON null), 아니면 n개를 복사한다(n == 0이면 빈 슬라이스). */
tangstd_policy_ip_list_spec *tangstd_policy_new_ip_list_spec(const char *purpose, const char *const *items, size_t n);
tangstd_policy_owner_spec   *tangstd_policy_new_owner_spec(void);
/* 위 네 생성자로 만든 spec을 해제한다. 그 밖 spec이면 아무것도 하지 않는다. NULL 안전. */
void tangstd_policy_spec_free(tangine_spec *s);

/* SpecName() */
const char *tangstd_policy_header_spec_spec_name(const tangstd_policy_header_spec *s);
const char *tangstd_policy_role_spec_spec_name(const tangstd_policy_role_spec *s);
const char *tangstd_policy_ip_list_spec_spec_name(const tangstd_policy_ip_list_spec *s);
const char *tangstd_policy_owner_spec_spec_name(const tangstd_policy_owner_spec *s);
/* Validate(): 문제없으면 NULL, 아니면 오류(호출자 tangine_error_free).
   base.validate는 같은 판정을 TANGINE_OK / TANGINE_ERR_INVALID_ARG로 돌려준다. */
tangine_error *tangstd_policy_header_spec_validate(const tangstd_policy_header_spec *s);
tangine_error *tangstd_policy_role_spec_validate(const tangstd_policy_role_spec *s);
tangine_error *tangstd_policy_ip_list_spec_validate(const tangstd_policy_ip_list_spec *s);
tangine_error *tangstd_policy_owner_spec_validate(const tangstd_policy_owner_spec *s);

/* --- 규칙 (tangine_verdict_func) --- */
/* HasHeader — in: header string, headers map[string]string. HeaderSpec이 있으면 header보다 앞선다. */
tangine_status tangstd_policy_has_header(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence);
/* IsAuthenticated — in: user any */
tangine_status tangstd_policy_is_authenticated(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* IsIPInList — in: list []string, client-ip string. IPListSpec이 있으면 list보다 앞선다. */
tangine_status tangstd_policy_is_ip_in_list(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence);
/* IsInRole — in: user any, user-role any, role any. RoleSpec이 있으면 role보다 앞선다. */
tangine_status tangstd_policy_is_in_role(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence);
/* IsOwner — in: user any, user-id any, resource-owner any */
tangine_status tangstd_policy_is_owner(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                        void *user_data, double *out_verdict, void **out_evidence);
/* IsRateLimited — in: rate-limiter RateLimiter, client-ip string */
tangine_status tangstd_policy_is_rate_limited(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);

extern const tangine_registry tangstd_policy_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_POLICY_H */
