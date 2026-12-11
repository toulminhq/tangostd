#ifndef TANGOSTD_SESSION_INTERNAL_H
#define TANGOSTD_SESSION_INTERNAL_H

/* session 패키지 안에서만 쓰는 함수(공개 헤더 아님). */

#include <tangostd/session.h>

/* requireModel: Init으로 둔 모델. Init 전(또는 Init(NULL) 뒤)이면 NULL + *err에 오류. */
tangostd_session_model *tangostd__session_require_model(toulmin_error **err);

#endif /* TANGOSTD_SESSION_INTERNAL_H */
