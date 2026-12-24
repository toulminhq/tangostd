#ifndef TANGSTD_CLIENT_H
#define TANGSTD_CLIENT_H

/* tangstd client — Go github.com/tangine/tangweb/go/pkg/client 대응.
   요청 클라이언트(ip·User-Agent)를 세션·보안 활동 기록용으로 묘사한다. */

#include <tangine/tangine.h>

#ifdef __cplusplus
extern "C" {
#endif

/* do: Describe — in: ip string, user-agent string(둘 다 선택, 없으면 "").
   out: info map[string]any, 키(이 순서로 담는다):
     ip          — 45바이트 이하
     user-agent  — 앞뒤 공백을 자르고 512바이트 이하(UTF-8 경계에서 자름)
     browser     — Chrome, Edge, Firefox, Safari, Opera, Samsung Internet, curl, Hurl 또는 ""
     os          — Windows, macOS, iOS, Android, ChromeOS, Linux 또는 ""
     device-type — desktop, mobile, tablet 또는 ""
   흔한 브라우저·OS만 알아보며 GeoIP는 하지 않는다. 입력 형이 틀리면 오류(호출자 tangine_error_free). */
tangine_error *tangstd_client_describe(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                        void *user_data);

extern const tangine_registry tangstd_client_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_CLIENT_H */
