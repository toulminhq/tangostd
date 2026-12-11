#ifndef TANGOSTD_FILE_INTERNAL_H
#define TANGOSTD_FILE_INTERNAL_H

/* file 패키지 안에서만 쓰는 형·함수(공개 헤더 아님). */

#include <tangostd/file.h>

#include <stdbool.h>

/* Go *fs.PathError 대응: base.message = "<op> <path>: <strerror(err_no)>" */
#define TANGOSTD__FILE_PATH_ERROR_TYPE "*fs.PathError"
typedef struct tangostd__file_path_error {
    toulmin_error base;
    int           err_no;
} tangostd__file_path_error;

/* 경로 오류를 만든다. EXDEV는 Go os.Root처럼 "path escapes from parent"로 적는다. */
toulmin_error *tangostd__file_path_err(const char *op, const char *path, int err_no);

/* localFile */
typedef struct tangostd__file_local {
    tangostd_file_model model;
    char               *root;
} tangostd__file_local;

/* requireModel: Init으로 둔 모델. Init 전이면 NULL + *err. */
tangostd_file_model *tangostd__file_require_model(toulmin_error **err);

/* isNotFound: err 사슬에 errno ENOENT인 경로 오류가 있으면 true(Go errors.Is(err, fs.ErrNotExist)). */
bool tangostd__file_is_not_found(toulmin_error *err);

/* wrapNotFound: 없음이면 Wrap(404, "not_found", "file not found", err), 아니면 err 그대로. err는 가져간다. */
toulmin_error *tangostd__file_wrap_not_found(toulmin_error *err);

/* openLocalRoot: key가 루트 안의 상대 경로인지 보고(아니면 400 ServiceError), create면 루트를 먼저 만들고,
   루트를 연다. 성공 시 *root_fd(호출자 close)와 *name(정리된 key, 호출자 free). */
toulmin_error *tangostd__file_open_local_root(const char *root, const char *key, bool create, int *root_fd, char **name);

#endif /* TANGOSTD_FILE_INTERNAL_H */
