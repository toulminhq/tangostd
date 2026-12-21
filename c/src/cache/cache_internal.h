#ifndef TANGSTD_CACHE_INTERNAL_H
#define TANGSTD_CACHE_INTERNAL_H

/* cache 패키지 안에서만 쓰는 함수(공개 헤더 아님). */

#include <tangstd/cache.h>

/* requireModel: Init으로 둔 모델. Init 전(또는 Init(NULL) 뒤)이면 NULL + *err에 오류. */
tangstd_cache_model *tangstd__cache_require_model(tangine_error **err);

#endif /* TANGSTD_CACHE_INTERNAL_H */
