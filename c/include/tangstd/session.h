#ifndef TANGSTD_SESSION_H
#define TANGSTD_SESSION_H

/* tangstd session — Go github.com/tangine/tangmodel/go/pkg/session 대응.
   TTL 기반 사용자 상태 저장소(login, cart 등). 백엔드는 tangstd_session_init으로 주입하는 tangstd_session_model.

   Go SessionModel 인터페이스 → 함수 포인터 구조체 + self.
   - Go context.Context 인자 자리에는 do가 받은 tangine_context를 넘긴다(NULL 가능, 메모리 구현은 쓰지 않는다).
   - set: value(차용)를 JSON으로 인코딩해 저장한다. ttl_ns는 time.Duration(나노초).
   - get: 살아 있는 값을 JSON에서 디코딩해 *out에 넘긴다(호출자 tangine_value_release).
     Go는 dst(포인터)의 형으로 디코딩하지만 C는 any로 디코딩한다(객체 → MAP, 배열 → LIST,
     정수로 읽히는 수 → INT, 그 밖의 수 → FLOAT, 문자열 → STRING, null → nil).
     없거나 만료되면 *found = false, 오류 없음, *out은 건드리지 않는다.
   - del: 키를 지운다. 없는 키는 오류가 아니다.
   - destroy: 모델을 놓는다(C 전용, Go는 GC). */

#include <tangine/tangine.h>

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct tangstd_session_model {
    tangine_error *(*set)(void *self, tangine_context *ctx, const char *key, const tangine_value *value, int64_t ttl_ns);
    tangine_error *(*get)(void *self, tangine_context *ctx, const char *key, bool *found, tangine_value **out);
    tangine_error *(*del)(void *self, tangine_context *ctx, const char *key);
    void (*destroy)(void *self);
    void *self;
} tangstd_session_model;

/* Init: do 함수(Set/Get/Delete)가 쓰는 패키지 모델을 둔다(차용, NULL = 설정 해제).
   모델은 do를 부르는 동안 살아 있어야 한다. */
void tangstd_session_init(tangstd_session_model *model);

/* NewMemorySession: 인메모리 모델(재시작하면 사라진다). 놓을 때는 m->destroy(m->self).
   할당 실패 시 NULL. 동시 접근은 내부 잠금으로 보호한다. */
tangstd_session_model *tangstd_session_new_memory_session(void);

/* do: Set — in: key string, value string, ttl int64(초). Init 전이면 오류. */
tangine_error *tangstd_session_set(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data);
/* do: Get — in: key string; out: found bool, value string.
   없거나 만료되면 false와 빈 문자열, 저장된 빈 문자열이면 true와 빈 문자열을 쓴다.
   저장된 값이 문자열이 아니면 오류. Init 전이면 오류. */
tangine_error *tangstd_session_get(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data);
/* do: Delete — in: key string. 없는 키는 오류가 아니다. Init 전이면 오류. */
tangine_error *tangstd_session_delete(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs, void *user_data);

extern const tangine_registry tangstd_session_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_SESSION_H */
