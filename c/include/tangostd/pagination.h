#ifndef TANGOSTD_PAGINATION_H
#define TANGOSTD_PAGINATION_H

/* tangostd pagination — Go github.com/toulminhq/tangostd/go/pagination 대응.
   목록 응답 꼴 두 가지. 함수는 없고 TANGO 호출 함수도 없다(Funcs는 빈 registry).

   Go는 제네릭 Page[T]·Cursor[T]({Items []T, …})다. C에는 제네릭이 없으므로 항목을
   toulmin_value LIST 하나(항목은 아무 값)로 둔다. 필드 소유는 구조체를 채운 쪽이 정한다
   (이 패키지는 만들지도 놓지도 않는다).

   JSON 이름(Go 태그): Page {items, total}, Cursor {items, next_cursor, has_next}. */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Page: 쪽 번호 방식. items는 LIST, total은 전체 개수. */
typedef struct tangostd_pagination_page {
    toulmin_value *items;
    int64_t total;
} tangostd_pagination_page;

/* Cursor: 커서 방식. items는 LIST, next_cursor는 다음 쪽 커서(없으면 ""), has_next는 다음 쪽이 있는지. */
typedef struct tangostd_pagination_cursor {
    toulmin_value *items;
    const char *next_cursor;
    bool has_next;
} tangostd_pagination_cursor;

/* Funcs — 비어 있다(Go pagination.Funcs = toulmin.Registry{}) */
extern const toulmin_registry tangostd_pagination_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_PAGINATION_H */
