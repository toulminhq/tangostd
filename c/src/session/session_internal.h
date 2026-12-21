#ifndef TANGSTD_SESSION_INTERNAL_H
#define TANGSTD_SESSION_INTERNAL_H

/* session 패키지 안에서만 쓰는 함수(공개 헤더 아님). */

#include <tangstd/session.h>

/* requireModel: Init으로 둔 모델. Init 전(또는 Init(NULL) 뒤)이면 NULL + *err에 오류. */
tangstd_session_model *tangstd__session_require_model(tangine_error **err);

#endif /* TANGSTD_SESSION_INTERNAL_H */
