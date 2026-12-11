#ifndef TANGOSTD_FILE_H
#define TANGOSTD_FILE_H

/* tangostd file — Go github.com/toulminhq/tangostd/go/file 대응.
   파일/객체 저장소 Upload/Download/Delete. 백엔드는 tangostd_file_init으로 주입하는 tangostd_file_model.
   이 포트에는 로컬 디스크 백엔드만 있다(Go NewS3File은 옮기지 않았다).

   Go FileModel 인터페이스 → 함수 포인터 구조체 + self.
   - Go context.Context 인자 자리에는 do가 받은 toulmin_context를 넘긴다(NULL 가능, 로컬 구현은 쓰지 않는다).
   - upload: body(차용, n바이트)를 key에 쓴다. Go io.Reader 대신 바이트 배열이다.
   - download: key의 내용을 *out(malloc, NUL 종료, 호출자 free)과 *out_n에 넘긴다.
     Go io.ReadCloser 대신 다 읽은 바이트 배열이다.
   - del: key를 지운다. 이미 없는 파일은 오류가 아니다.
   - destroy: 모델을 놓는다(C 전용, Go는 GC).
   오류: 로컬 백엔드의 파일 시스템 오류는 type 태그 "*fs.PathError"의 오류다(메시지 "<op> <path>: <strerror>").
   key가 절대 경로이거나 루트 밖으로 나가면(".."), 빈 문자열이면 400 tangostd_service_error
   (code "bad_request", "invalid file key"). 루트 안의 심볼릭 링크로 루트 밖에 닿는 것도 오류다
   ("path escapes from parent"). */

#include <toulmin/toulmin.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct tangostd_file_model {
    toulmin_error *(*upload)(void *self, toulmin_context *ctx, const char *key, const void *body, size_t n);
    toulmin_error *(*download)(void *self, toulmin_context *ctx, const char *key, char **out, size_t *out_n);
    toulmin_error *(*del)(void *self, toulmin_context *ctx, const char *key);
    void (*destroy)(void *self);
    void *self;
} tangostd_file_model;

/* Init: do 함수(Upload/Download/Delete)가 쓰는 패키지 모델을 둔다(차용, NULL = 설정 해제). */
void tangostd_file_init(tangostd_file_model *model);

/* NewLocalFile: 로컬 파일 시스템 모델. root는 복사한다. 놓을 때는 m->destroy(m->self). 할당 실패 시 NULL.
   모든 경로는 root 아래로만 풀린다(Linux openat2 RESOLVE_BENEATH, Go os.Root 대응). */
tangostd_file_model *tangostd_file_new_local_file(const char *root);

/* do: Upload — in: key string, body string; out: key string. Init 전이면 오류. */
toulmin_error *tangostd_file_upload(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: Download — in: key string; out: body string. 없는 파일은 404 tangostd_service_error
   (code "not_found", "file not found", cause = 백엔드 오류). Init 전이면 오류. */
toulmin_error *tangostd_file_download(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);
/* do: Delete — in: key string. 이미 없는 파일은 성공. Init 전이면 오류. */
toulmin_error *tangostd_file_delete(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs, void *user_data);

extern const toulmin_registry tangostd_file_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_FILE_H */
