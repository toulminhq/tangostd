#ifndef TANGOSTD_INTERNAL_H
#define TANGOSTD_INTERNAL_H

/* tangostd/c 패키지끼리 쓰는 내부 헬퍼(공개 헤더 아님, 접두사 tangostd__).
   Go 표준 라이브러리(fmt %v, encoding/json, encoding/base64, time 형식)의 C 대응과
   toulmin.Arg[T] 꼴 읽기 도우미다. */

#include <toulmin/toulmin.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- 늘어나는 문자열 버퍼. 할당 실패는 failed에 래치한다. data는 NUL 종료(쓴 적이 없으면 NULL). --- */
typedef struct tangostd__buf { char *data; size_t len, cap; bool failed; } tangostd__buf;
void  tangostd__buf_putn(tangostd__buf *b, const char *s, size_t n);
void  tangostd__buf_puts(tangostd__buf *b, const char *s);
void  tangostd__buf_putc(tangostd__buf *b, char c);
void  tangostd__buf_printf(tangostd__buf *b, const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;
/* 버퍼 내용을 넘겨준다(빈 버퍼면 ""를 할당). 실패했으면 NULL. b는 비워진다. */
char *tangostd__buf_take(tangostd__buf *b);
void  tangostd__buf_free(tangostd__buf *b);

/* printf 꼴로 새 문자열(호출자 free). */
char *tangostd__sprintf(const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 1, 2)))
#endif
    ;

/* --- Go fmt %v --- */
/* 값 v를 Go fmt.Sprint(v)/%v와 같은 꼴로 쓴다: nil "<nil>", 목록 "[a b]", 맵 "map[k:v]"(키 정렬),
   실수 strconv 'g' 최단, 시각 "2006-01-02 15:04:05.999999999 +0000 UTC", 오류는 메시지. */
void  tangostd__fmt_v(tangostd__buf *b, const toulmin_value *v);
char *tangostd__sprint_v(const toulmin_value *v);              /* 호출자 free */
/* strconv.FormatFloat(f, fmt, -1, 64) — fmt는 'g'(%v) 또는 'f'. */
void  tangostd__fmt_float(tangostd__buf *b, double f, char fmt);

/* --- time --- */
/* time.Now().UnixNano() — 시험에서 바꿔 끼울 수 있다(NULL이면 실제 시계). */
extern int64_t (*tangostd__now_hook)(void);
int64_t tangostd__now(void);
/* RFC3339Nano(UTC, 끝 0 제거, "Z"). */
void    tangostd__fmt_rfc3339nano(tangostd__buf *b, int64_t unix_nano);
/* RFC3339 또는 RFC3339Nano 문자열 → 유닉스 나노초. 형식이 틀리면 false. */
bool    tangostd__parse_rfc3339(const char *s, int64_t *out);

/* --- encoding/json --- */
/* json.Marshal(v): 맵 키 정렬, HTML 문자(<>&, U+2028/9) 이스케이프, 시각 RFC3339Nano, 바이트 base64.
   PTR 값은 encode_ptr이 있으면 그것으로, 없으면 오류. */
typedef toulmin_error *(*tangostd__json_ptr_encoder)(tangostd__buf *b, const toulmin_value *v);
toulmin_error *tangostd__json_encode(tangostd__buf *b, const toulmin_value *v, tangostd__json_ptr_encoder encode_ptr);
/* json.Unmarshal(data, &any): 객체 → MAP(나온 순서, 같은 키는 나중 값), 배열 → LIST, 수 → FLOAT,
   문자열 → STRING, true/false → BOOL, null → nil. 오류 메시지는 Go와 같은 줄기("invalid character …",
   "unexpected end of JSON input"). plain_numbers면 Decoder.UseNumber + plainNumbers처럼
   정수로 읽히는 수는 INT, 나머지는 FLOAT. */
toulmin_error *tangostd__json_decode(const char *s, size_t n, bool plain_numbers, toulmin_value **out);
/* JSON 문자열 리터럴(따옴표 포함) */
void           tangostd__json_string(tangostd__buf *b, const char *s, size_t n);

/* --- encoding/base64 --- */
typedef enum { TANGOSTD__B64_STD, TANGOSTD__B64_RAW_STD, TANGOSTD__B64_URL, TANGOSTD__B64_RAW_URL } tangostd__b64;
char *tangostd__base64_encode(const void *p, size_t n, tangostd__b64 enc);                 /* 호출자 free */
/* 실패 시 NULL. *out_n에 길이. 결과는 NUL 종료(호출자 free). */
unsigned char *tangostd__base64_decode(const char *s, size_t n, tangostd__b64 enc, size_t *out_n);
/* encoding/hex */
char *tangostd__hex_encode(const void *p, size_t n);                                      /* 호출자 free */

/* --- toulmin.Arg[T] / OptArg[T] 꼴 읽기 ---
   arg_*: 빠짐·nil·형 다름은 toulmin_arg의 오류를 그대로 돌려준다.
   opt_*: 빠지거나 nil이면 Go 영값("" / 0 / false)이고 오류 없음. 형이 다르면 오류.
   문자열 *out은 새로 할당(호출자 free). 실패하면 *out은 NULL(문자열) 또는 영값. */
toulmin_error *tangostd__arg_string(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, char **out);
toulmin_error *tangostd__arg_int(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, int64_t *out);
toulmin_error *tangostd__arg_float(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, double *out);
toulmin_error *tangostd__arg_bool(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, bool *out);
toulmin_error *tangostd__opt_string(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, char **out);
toulmin_error *tangostd__opt_int(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, int64_t *out);
toulmin_error *tangostd__opt_float(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, double *out);
toulmin_error *tangostd__opt_bool(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name, bool *out);
/* Arg[*T] / OptArg[*T]: PTR 값의 형 태그가 type(예 "*approve.Budget")이어야 한다.
   *out은 값 참조(호출자 release), 데이터는 toulmin_value_ptr_data(*out). opt는 없으면 *out = NULL. */
toulmin_error *tangostd__arg_ptr(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                 const char *type, toulmin_value **out);
toulmin_error *tangostd__opt_ptr(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                 const char *type, toulmin_value **out);
/* []string 입력: LIST의 모든 항목이 STRING이어야 한다(아니면 "want []string, got …" 오류). */
toulmin_error *tangostd__arg_strings(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                     toulmin_value **out);
toulmin_error *tangostd__opt_strings(toulmin_context *ctx, toulmin_spec *const *specs, size_t n, const char *name,
                                     toulmin_value **out);

/* 문자열 목록 해제 도우미 */
void tangostd__free_strv(char **v, size_t n);

double tangostd__minimum(const toulmin_eval_result *items, size_t n);
bool tangostd__merge_trace(const toulmin_eval_result *items, size_t n, const toulmin_trace_entry **out, size_t *len);

#endif /* TANGOSTD_INTERNAL_H */
