#ifndef TANGOSTD_RESPONSE_INTERNAL_H
#define TANGOSTD_RESPONSE_INTERNAL_H

/* response 패키지 안에서 나눠 쓰는 비공개 함수(Go 소문자 함수 대응). 시험도 이 헤더를 쓴다. */

#include <tangostd/response.h>

/* addCookie: 현재 Value의 cookies에 c를 더해 저장한다(c의 내용을 가져가고 *c를 비운다). */
toulmin_error *tangostd__response_add_cookie(toulmin_context *ctx, tangostd_response_http_cookie *c);
/* setKind: next를 저장하되 현재 headers·cookies를 이어받는다(next의 내용을 가져가고 *next를 비운다). */
toulmin_error *tangostd__response_set_kind(toulmin_context *ctx, tangostd_response_value *next);
/* v를 맥락 "response"에 저장한다(v의 내용을 가져가고 *v를 비운다). */
toulmin_error *tangostd__response_store(toulmin_context *ctx, tangostd_response_value *v);
/* http.Header.Add(name, value) — 키는 정규형으로. */
toulmin_error *tangostd__response_header_add(tangostd_response_value *v, const char *name, const char *value);
/* textproto.CanonicalMIMEHeaderKey(s). 호출자 free. */
char *tangostd__response_canonical_header_key(const char *s);
void  tangostd__response_cookie_clear(tangostd_response_http_cookie *c);
void  tangostd__response_file_data_clear(tangostd_response_file_data *f);

/* contentTypeOf: 확장자로 등록된 형(Go mime 내장 표), 없으면 application/octet-stream. 정적 문자열. */
const char *tangostd__response_content_type_of(const char *name);
/* hasDotDot: "/"·"\"로 나눈 요소 중 ".."가 있는가 */
bool tangostd__response_has_dot_dot(const char *p);
/* isRedirectStatus: 301, 302, 303, 307, 308 */
bool tangostd__response_is_redirect_status(int64_t s);
/* parseSameSite: ""·lax → Lax, strict, none(대소문자 무시), 그 밖 오류 */
toulmin_error *tangostd__response_parse_same_site(const char *s, int *out);
/* optBool: 입력이 없으면 def, nil이면 false, 다른 형이면 오류 */
toulmin_error *tangostd__response_opt_bool(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                           const char *name, bool def, bool *out);
/* optStrings: names[i]의 선택 문자열 입력을 out[i]에(없으면 "", 호출자 free). 처음 형이 다른 입력이 오류
   (그때 out은 모두 NULL). */
toulmin_error *tangostd__response_opt_strings(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                              const char *const *names, size_t k, char **out);
/* readCookie: Cookie의 입력을 *out에(호출자 tangostd__response_cookie_clear). */
toulmin_error *tangostd__response_read_cookie(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                              tangostd_response_http_cookie *out);
/* readFileData: File의 입력을 *out에(호출자 tangostd__response_file_data_clear). */
toulmin_error *tangostd__response_read_file_data(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                                 tangostd_response_file_data *out);
/* Go %q(strconv.Quote) 꼴로 s를 따옴표로 감싼 새 문자열(호출자 free). */
char *tangostd__response_quote(const char *s);

#endif /* TANGOSTD_RESPONSE_INTERNAL_H */
