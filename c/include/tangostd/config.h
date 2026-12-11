#ifndef TANGOSTD_CONFIG_H
#define TANGOSTD_CONFIG_H

/* tangostd config — Go github.com/toulminhq/tangostd/go/config 대응.
   환경 변수 읽기. TANGO 호출 함수는 없다(Funcs는 빈 registry).

   - get: getenv(key). 없으면 "" (NULL을 돌려주지 않는다). 차용 포인터이며
     환경이 바뀌면(setenv·unsetenv·putenv) 무효가 된다(getenv와 같다).
   - must_get: 값이 ""이면 "required env var not set: KEY"를 stderr에 쓰고 abort()한다.
     Go는 recover할 수 있는 panic이지만 C에는 그런 것이 없어 프로세스를 끝낸다. */

#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

const char *tangostd_config_get(const char *key);
const char *tangostd_config_must_get(const char *key);

/* Funcs — 비어 있다(Go config.Funcs = toulmin.Registry{}) */
extern const toulmin_registry tangostd_config_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_CONFIG_H */
