#ifndef TANGSTD_REDACT_H
#define TANGSTD_REDACT_H

/* tangstd redact — Go github.com/tangine/tangauth/go/pkg/redact 대응.
   민감한 로그 속성 값을 가린다. TANGDOWN 호출 함수는 없다(Funcs는 빈 registry).

   Go ReplaceAttr(keys)는 slog.HandlerOptions.ReplaceAttr에 넣는 클로저(groups, slog.Attr)다.
   C에는 slog·클로저가 없으므로 키 목록과 속성 (키, 값)을 한 번에 받는 함수로 둔다(groups는 쓰지 않아 뺐다).
   - 키 목록: Go map[string]bool에서 true인 키들의 배열. 비교는 정확히 같은 바이트열이다.
   - 속성 키를 유니코드 소문자로 바꿔(strings.ToLower) 목록에 있으면 tangstd_redact_redacted 문자열 값을,
     없으면 value를 그대로 돌려준다. value는 차용, 돌려주는 값은 새 참조(호출자 tangine_value_release).
     할당 실패 시 NULL. 키는 바뀌지 않으므로 돌려주지 않는다. */

#include <tangine/tangine.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Redacted: 가린 값 "[REDACTED]" */
extern const char tangstd_redact_redacted[];

/* DefaultKeys: 기본 민감 키(소문자, snake·kebab 둘 다) */
extern const char *const tangstd_redact_default_keys[];
extern const size_t tangstd_redact_default_keys_n;

tangine_value *tangstd_redact_replace_attr(const char *const *sensitive_keys, size_t n_keys, const char *key,
                                            tangine_value *value);

/* Funcs — 비어 있다(Go redact.Funcs = tangine.Registry{}) */
extern const tangine_registry tangstd_redact_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_REDACT_H */
