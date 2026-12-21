#define _POSIX_C_SOURCE 200809L
#include <tangstd/response.h>

/* Funcs — response 패키지의 TANGDOWN 호출 함수 (JSON, JSONStatus, NoContent, Redirect, File, Cookie, ClearCookie, Header).
   JSON은 아무 입력 이름이나 받는다(`in:` 와일드카드): 그것이 응답 필드다. */
static const tangine_func_entry entries[] = {
    {"JSON", NULL, tangstd_response_json, "\n"
                                           "in:\n"
                                           "  \"*\": any\n"},
    {"JSONStatus", NULL, tangstd_response_json_status, "\n"
                                                        "in:\n"
                                                        "  status: int64\n"
                                                        "  body: map[string]any\n"},
    {"NoContent", NULL, tangstd_response_no_content, NULL},
    {"Redirect", NULL, tangstd_response_redirect, "\n"
                                                   "in:\n"
                                                   "  location: string\n"
                                                   "  status: int64\n"},
    {"File", NULL, tangstd_response_file, "\n"
                                           "in:\n"
                                           "  path: string\n"
                                           "  content: string\n"
                                           "  filename: string\n"
                                           "  content-type: string\n"
                                           "  disposition: string\n"},
    {"Cookie", NULL, tangstd_response_cookie, "\n"
                                               "in:\n"
                                               "  name: string\n"
                                               "  value: string\n"
                                               "  max-age: int64\n"
                                               "  path: string\n"
                                               "  domain: string\n"
                                               "  secure: bool\n"
                                               "  http-only: bool\n"
                                               "  same-site: string\n"},
    {"ClearCookie", NULL, tangstd_response_clear_cookie, "\n"
                                                          "in:\n"
                                                          "  name: string\n"
                                                          "  path: string\n"
                                                          "  domain: string\n"},
    {"Header", NULL, tangstd_response_header, "\n"
                                               "in:\n"
                                               "  name: string\n"
                                               "  value: string\n"},
};

const tangine_registry tangstd_response_funcs = {entries, sizeof entries / sizeof entries[0]};
