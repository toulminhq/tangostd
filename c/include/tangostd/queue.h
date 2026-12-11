#ifndef TANGOSTD_QUEUE_H
#define TANGOSTD_QUEUE_H

/* queue — 토픽 발행/구독 (Go tangostd/queue 대응).
   memory 백엔드는 핸들러를 동기 호출한다. durable 백엔드는 밖에서 만들어 SetBackend로 넣는다.
   Go의 Start/Starter(폴링 루프, context 취소)와 otel traceparent 전파는 옮기지 않았다. */

#include <stdbool.h>
#include <stddef.h>
#include <toulmin/toulmin.h>

/* 센티널 오류: Go는 errors.Is(err, ErrX)로 가리고, C는 toulmin_error_as(err, TANGOSTD_QUEUE_ERR_X)로 가린다. */
#define TANGOSTD_QUEUE_ERR_NOT_INITIALIZED "queue.ErrNotInitialized" /* "queue: not initialized, call Init first" */
#define TANGOSTD_QUEUE_ERR_TX_UNSUPPORTED "queue.ErrTxUnsupported"   /* "queue: tx-bound publish not supported by current backend" */

/* PublishConfig — 발행 한 번의 옵션. delay는 초, priority는 "high"/"normal"/"low"(차용). */
typedef struct tangostd_queue_publish_config {
    int delay;
    const char *priority;
} tangostd_queue_publish_config;

/* 토픽 핸들러: msg는 JSON 바이트(차용). 돌려준 오류의 소유는 호출자(Publish)에게 넘어간다. */
typedef toulmin_error *(*tangostd_queue_handler)(toulmin_context *ctx, const char *msg, size_t n, void *user_data);

/* Backend — 포트 인터페이스. data·cfg는 차용. tx는 드라이버 중립(void *). */
typedef struct tangostd_queue_backend {
    toulmin_error *(*publish)(void *self, toulmin_context *ctx, const char *topic, const char *data, size_t n,
                              const tangostd_queue_publish_config *cfg);
    toulmin_error *(*publish_tx)(void *self, toulmin_context *ctx, void *tx, const char *topic, const char *data,
                                 size_t n, const tangostd_queue_publish_config *cfg);
    void *self;
} tangostd_queue_backend;

/* Init: "memory"만 받는다. 다른 이름은 오류(상태를 바꾸지 않는다). ctx는 쓰지 않는다(NULL 가능). */
toulmin_error *tangostd_queue_init(toulmin_context *ctx, const char *backend_name);

/* SetBackend: backend를 빌려 설치한다(Close나 다음 SetBackend까지 살아 있어야 한다). 등록된 핸들러는 유지. */
void tangostd_queue_set_backend(const tangostd_queue_backend *backend);

/* Subscribe: 토픽 핸들러를 등록 순서대로 쌓는다. Go는 Init 전에 부르면 panic이고 C는 오류를 돌려준다
   (ErrNotInitialized). 할당 실패도 오류. */
toulmin_error *tangostd_queue_subscribe(const char *topic, tangostd_queue_handler handler, void *user_data);

/* Close: 전역 상태(초기화 여부, 핸들러, 백엔드)를 비운다. 항상 NULL. */
toulmin_error *tangostd_queue_close(void);

/* PublishTx: payload를 JSON으로 바꿔 backend->publish_tx에 넘긴다. payload는 차용.
   cfg == NULL은 기본값(delay 0, priority "normal"). Go의 PublishOption(WithDelay/WithPriority) 대신
   설정 구조체를 직접 넘긴다. */
toulmin_error *tangostd_queue_publish_tx(toulmin_context *ctx, void *tx, const char *topic,
                                         const toulmin_value *payload, const tangostd_queue_publish_config *cfg);

/* WithTx: base에 트랜잭션 tx를 실은 컨텍스트를 out에 만들어 돌려준다(get/set은 base에 넘긴다).
   이 컨텍스트로 부른 Publish do는 backend->publish_tx로 간다. tx == NULL은 트랜잭션 없음.
   out은 호출자 소유이고 base보다 오래 살면 안 된다. 바깥쪽 WithTx가 안쪽을 가린다. */
typedef struct tangostd_queue_tx_context {
    toulmin_context ctx;
    toulmin_context *base;
    void *tx;
} tangostd_queue_tx_context;
toulmin_context *tangostd_queue_with_tx(tangostd_queue_tx_context *out, toulmin_context *base, void *tx);

/* Publish do — in: topic(string), payload(any, null 불가), delay(int, 선택), priority(string, 선택) */
toulmin_error *tangostd_queue_publish(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                      void *user_data);

extern const toulmin_registry tangostd_queue_funcs;

#endif
