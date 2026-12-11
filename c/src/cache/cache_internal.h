#ifndef TANGOSTD_CACHE_INTERNAL_H
#define TANGOSTD_CACHE_INTERNAL_H

/* cache 패키지 안에서만 쓰는 함수(공개 헤더 아님). */

#include <tangostd/cache.h>

/* requireModel: Init으로 둔 모델. Init 전(또는 Init(NULL) 뒤)이면 NULL + *err에 오류. */
tangostd_cache_model *tangostd__cache_require_model(toulmin_error **err);

#endif /* TANGOSTD_CACHE_INTERNAL_H */
