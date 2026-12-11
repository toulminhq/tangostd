#ifndef TANGOSTD_RESPONSE_H
#define TANGOSTD_RESPONSE_H

/* tangostd response — Go github.com/toulminhq/tangostd/go/response 대응.
   do 함수들이 맥락 키 "response"(TANGOSTD_RESPONSE_CTX_KEY)에 응답 Value를 쌓고, 호스트는
   tangostd_response_from으로 읽는다. 맥락에는 형 태그 TANGOSTD_RESPONSE_VALUE_TYPE("response.Value")의
   PTR 값(데이터 = 힙의 tangostd_response_value *)으로 둔다. 맥락은
   toulmin_map_context_set_value_destructor(ctx, toulmin_value_release)를 건 map_context여야 한다.

   Go Value의 http.Header·*http.Cookie는 그 형이 쓰는 필드만 C 구조체로 옮겼다(아래).
   net/http.ResponseWriter에 쓰는 부분은 Go 패키지에도 없다(호스트 몫). */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* CtxKey — do 함수들이 Value를 두는 예약 맥락 키 */
#define TANGOSTD_RESPONSE_CTX_KEY "response"
/* 맥락 값의 형 태그(Go %T) */
#define TANGOSTD_RESPONSE_VALUE_TYPE "response.Value"

/* Kind — 응답 종류(Go string 형). Value.kind는 이 정적 문자열 중 하나를 가리킨다. ""은 영값(종류 do가 돌지 않음). */
#define TANGOSTD_RESPONSE_KIND_JSON       "json"
#define TANGOSTD_RESPONSE_KIND_NO_CONTENT "no-content"
#define TANGOSTD_RESPONSE_KIND_REDIRECT   "redirect"
#define TANGOSTD_RESPONSE_KIND_FILE       "file"

/* http.SameSite 대응(값도 Go와 같다). 0은 영값(정하지 않음). */
typedef enum tangostd_response_same_site {
    TANGOSTD_RESPONSE_SAME_SITE_DEFAULT_MODE = 1,
    TANGOSTD_RESPONSE_SAME_SITE_LAX_MODE     = 2,
    TANGOSTD_RESPONSE_SAME_SITE_STRICT_MODE  = 3,
    TANGOSTD_RESPONSE_SAME_SITE_NONE_MODE    = 4
} tangostd_response_same_site;

/* *http.Cookie 중 이 패키지가 쓰는 필드. 문자열은 소유(NULL = ""). max_age는 Go MaxAge(int):
   0 = 세션 쿠키, 음수 = 지움(net/http가 Max-Age=0으로 씀). */
typedef struct tangostd_response_http_cookie {
    char   *name;
    char   *value;
    char   *path;
    char   *domain;
    int64_t max_age;
    bool    secure;
    bool    http_only;
    int     same_site;   /* tangostd_response_same_site 또는 0 */
} tangostd_response_http_cookie;

/* http.Header의 한 키: name은 정규형(textproto.CanonicalMIMEHeaderKey), values는 Add한 순서. 모두 소유. */
typedef struct tangostd_response_http_header {
    char   *name;
    char  **values;
    size_t  n_values;
} tangostd_response_http_header;

/* FileData — KindFile 응답의 파일. path(호스트가 내보내는 로컬 파일)와 content(바이트) 중 정확히 하나.
   content가 NULL이면 Go nil, 아니면 content_len 바이트. 문자열은 소유(NULL = ""). */
typedef struct tangostd_response_file_data {
    char          *path;
    unsigned char *content;
    size_t         content_len;
    char          *filename;
    char          *content_type;
    char          *disposition;
} tangostd_response_file_data;

/* Value — 워크플로가 맥락 "response"에 쌓는 HTTP 응답.
   status 0 = OpenAPI 성공 상태. body는 KindJSON의 map[string]any(소유한 참조 하나, NULL = nil),
   location은 KindRedirect, file은 KindFile. headers·cookies는 Header·Cookie·ClearCookie가 더하고
   모든 do가 이어받는다. */
typedef struct tangostd_response_value {
    const char                  *kind;      /* 정적 문자열(소유 아님). NULL = "" */
    int                          status;
    toulmin_value               *body;
    char                        *location;
    tangostd_response_file_data  file;
    tangostd_response_http_header *headers;
    size_t                       n_headers;
    tangostd_response_http_cookie *cookies;
    size_t                       n_cookies;
} tangostd_response_value;

/* From — 맥락 "response"의 Value를 *out에 깊이 복사한다(호출자가 tangostd_response_value_clear).
   없거나 다른 값이면(또는 복사할 메모리가 없으면) false이고 *out은 영값이다. */
bool tangostd_response_from(toulmin_context *ctx, tangostd_response_value *out);
/* Value가 소유한 것을 모두 놓고 영값으로 만든다. NULL 안전. */
void tangostd_response_value_clear(tangostd_response_value *v);

/* do: JSON — in: "*": any. 입력 이름 전부가 본문 필드다(없는 맥락 참조는 nil). KindJSON, status 0. */
toulmin_error *tangostd_response_json(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: JSONStatus — in: status int64(100–599, 필수), body map[string]any(선택, 없거나 nil이면 빈 객체). */
toulmin_error *tangostd_response_json_status(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data);
/* do: NoContent — 입력 없음. KindNoContent, 204. */
toulmin_error *tangostd_response_no_content(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                            void *user_data);
/* do: Redirect — in: location string(필수, 비지 않음), status int64(301·302·303·307·308, 기본 302). */
toulmin_error *tangostd_response_redirect(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data);
/* do: File — in: path·content(정확히 하나), filename, content-type, disposition(모두 string). */
toulmin_error *tangostd_response_file(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: Cookie — in: name(필수), value, max-age int64, path(기본 "/"), domain, secure·http-only bool(기본 true),
   same-site("lax" 기본, "strict", "none"; none은 secure가 필요). */
toulmin_error *tangostd_response_cookie(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                        void *user_data);
/* do: ClearCookie — in: name(필수), path(기본 "/"), domain. MaxAge -1, Secure·HttpOnly·SameSite=Lax. */
toulmin_error *tangostd_response_clear_cookie(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                              void *user_data);
/* do: Header — in: name(필수, 비지 않음), value(필수). http.Header.Add처럼 쌓인다. */
toulmin_error *tangostd_response_header(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                        void *user_data);

extern const toulmin_registry tangostd_response_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_RESPONSE_H */
