#ifndef TANGOSTD_CLIENT_INTERNAL_H
#define TANGOSTD_CLIENT_INTERNAL_H

/* client 패키지 안에서만 쓰는 함수(Go의 비공개 함수 browserOf, osOf, deviceOf, truncateUTF8 대응).
   문자열은 NUL 종료로 다룬다. */

#include <tangostd/client.h>

#include <stddef.h>

/* browserOf: ua의 브라우저 이름(정적 문자열, 모르면 "") */
const char *tangostd__client_browser_of(const char *ua);
/* osOf: ua의 OS 이름(정적 문자열, 모르면 "") */
const char *tangostd__client_os_of(const char *ua);
/* deviceOf: "tablet", "mobile", OS를 알면 "desktop", 아니면 "" */
const char *tangostd__client_device_of(const char *ua, const char *os);
/* truncateUTF8: s[0..n)를 max바이트 이하로, 끝이 올바른 UTF-8이 될 때까지 바이트를 덜어낸 길이를 돌려준다
   (Go처럼 잘린 문자열 전체가 utf8.ValidString이어야 한다). */
size_t tangostd__client_truncate_utf8(const char *s, size_t n, size_t max);

#endif /* TANGOSTD_CLIENT_INTERNAL_H */
