#ifndef TANGOSTD_TEXT_H
#define TANGOSTD_TEXT_H
#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

toulmin_error *tangostd_text_generate_slug(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
toulmin_error *tangostd_text_sanitize_html(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
/* do: TruncateText — in: text string, max-length int64(rune 수), suffix string(선택, 비거나 없으면 "...").
   out: truncated string. rune 수가 max-length 이하면 그대로, 넘으면 max-length rune까지 자르고 suffix를 붙인다.
   rune은 Go처럼 UTF-8로 센다(틀린 바이트 하나가 rune 하나이며, 잘린 결과에서는 U+FFFD가 된다).
   max-length가 음수거나 입력 형이 틀리면 오류(호출자 toulmin_error_free). */
toulmin_error *tangostd_text_truncate_text(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                           void *user_data);


extern const toulmin_registry tangostd_text_funcs;

#ifdef __cplusplus
}
#endif
#endif
