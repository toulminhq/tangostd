#ifndef TANGOSTD_CACHE_H
#define TANGOSTD_CACHE_H

/* tangostd cache — Go github.com/toulminhq/tangostd/go/cache 대응.
   TTL 기반 key-value 캐시. 백엔드는 tangostd_cache_init으로 주입하는 tangostd_cache_model.

   Go CacheModel 인터페이스 → 함수 포인터 구조체 + self.
   - Go context.Context 인자 자리에는 do가 받은 toulmin_context를 넘긴다(NULL 가능, 메모리 구현은 쓰지 않는다).
   - set: value(차용)를 JSON으로 인코딩해 저장한다. ttl_ns는 time.Duration(나노초).
   - get: 살아 있는 값을 JSON에서 디코딩해 *out에 넘긴다(호출자 toulmin_value_release).
     Go는 dst(포인터)의 형으로 디코딩하지만 C는 any로 디코딩한다(객체 → MAP, 배열 → LIST,
     정수로 읽히는 수 → INT, 그 밖의 수 → FLOAT, 문자열 → STRING, null → nil).
     없거나 만료되면 *found = false, 오류 없음, *out은 건드리지 않는다.
   - del: 키를 지운다. 없는 키는 오류가 아니다.
   - destroy: 모델을 놓는다(C 전용, Go는 GC). */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct tangostd_cache_model {
    toulmin_error *(*set)(void *self, toulmin_context *ctx, const char *key, const toulmin_value *value, int64_t ttl_ns);
    toulmin_error *(*get)(void *self, toulmin_context *ctx, const char *key, bool *found, toulmin_value **out);
    toulmin_error *(*del)(void *self, toulmin_context *ctx, const char *key);
    void (*destroy)(void *self);
    void *self;
} tangostd_cache_model;

/* Init: do 함수(Set/Get/Delete)가 쓰는 패키지 모델을 둔다(차용, NULL = 설정 해제).
   모델은 do를 부르는 동안 살아 있어야 한다. */
void tangostd_cache_init(tangostd_cache_model *model);

/* NewMemoryCache: 인메모리 모델(재시작하면 사라진다). 놓을 때는 m->destroy(m->self).
   할당 실패 시 NULL. 동시 접근은 내부 잠금으로 보호한다. */
tangostd_cache_model *tangostd_cache_new_memory_cache(void);

/* do: Set — in: key string, value string, ttl int64(초). Init 전이면 오류. */
toulmin_error *tangostd_cache_set(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: Get — in: key string; out: value string. 없거나 만료되면 아무것도 쓰지 않고 오류도 없다.
   저장된 값이 문자열이 아니면 오류. Init 전이면 오류. */
toulmin_error *tangostd_cache_get(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: Delete — in: key string. 없는 키는 오류가 아니다. Init 전이면 오류. */
toulmin_error *tangostd_cache_delete(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);

extern const toulmin_registry tangostd_cache_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_CACHE_H */
