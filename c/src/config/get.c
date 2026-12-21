#define _POSIX_C_SOURCE 200809L
#include <tangstd/config.h>

#include <stdio.h>
#include <stdlib.h>

/* Get: 환경 변수 값(없으면 "") */
const char *tangstd_config_get(const char *key) {
    const char *v = key ? getenv(key) : NULL;
    return v ? v : "";
}

/* MustGet: 값이 비어 있으면 알리고 끝낸다(Go panic 대응) */
const char *tangstd_config_must_get(const char *key) {
    const char *v = tangstd_config_get(key);
    if (v[0] == '\0') {
        fprintf(stderr, "required env var not set: %s\n", key ? key : "");
        abort();
    }
    return v;
}
