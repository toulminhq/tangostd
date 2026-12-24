#ifndef TANGSTD_PAGINATION_H
#define TANGSTD_PAGINATION_H

/* tangstd pagination — Go github.com/tangine/tangweb/go/pkg/pagination 대응.
   목록 응답 꼴 두 가지. 함수는 없고 TANGDOWN 호출 함수도 없다(Funcs는 빈 registry).

   Go는 제네릭 Page[T]·Cursor[T]({Items []T, …})다. C에는 제네릭이 없으므로 항목을
   tangine_value LIST 하나(항목은 아무 값)로 둔다. 필드 소유는 구조체를 채운 쪽이 정한다
   (이 패키지는 만들지도 놓지도 않는다).

   JSON 이름(Go 태그): Page {items, total}, Cursor {items, next_cursor, has_next}. */

#include <tangine/tangine.h>

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Page: 쪽 번호 방식. items는 LIST, total은 전체 개수. */
typedef struct tangstd_pagination_page {
    tangine_value *items;
    int64_t total;
} tangstd_pagination_page;

/* Cursor: 커서 방식. items는 LIST, next_cursor는 다음 쪽 커서(없으면 ""), has_next는 다음 쪽이 있는지. */
typedef struct tangstd_pagination_cursor {
    tangine_value *items;
    const char *next_cursor;
    bool has_next;
} tangstd_pagination_cursor;

/* Funcs — 비어 있다(Go pagination.Funcs = tangine.Registry{}) */
extern const tangine_registry tangstd_pagination_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_PAGINATION_H */
