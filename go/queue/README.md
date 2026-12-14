# queue

메시지 발행/구독 런타임. ssac `pkg/queue`를 옮긴 것으로, 발행 `Publish`는 toulmin do 꼴이고 나머지(초기화·구독·폴링·트랜잭션 발행)는 Go API다.

## 개요

`Init(ctx, "memory")`로 memory 백엔드를 쓰거나 `SetBackend(b)`로 외부에서 만든 durable 백엔드(postgres 등)를 설치한다. `Subscribe()`로 토픽 핸들러를 등록하고 `Start()`로 처리를 시작한다. memory 백엔드는 `Publish` 때 같은 프로세스 핸들러를 동기 호출한다. durable 백엔드는 행을 저장하고, 자체 폴링 루프(`Starter`)가 대기 메시지를 꺼내 핸들러에 보낸다. 전역 싱글톤 상태를 쓰며 `Close()`가 상태를 비운다.

## 백엔드 비교

| 항목 | memory | durable(외부, 예: postgres) |
|---|---|---|
| 초기화 | `Init(ctx, "memory")` | `SetBackend(b)` |
| Publish | 핸들러 동기 호출 | `fullend_queue` INSERT |
| Delivery | 즉시, 프로세스 내부 | 폴링, 여러 프로세스 가능 (`FOR UPDATE SKIP LOCKED`) |
| Delay | 무시됨(즉시 실행) | `deliver_at` 컬럼으로 지연 |
| Priority | 무시됨 | `priority` 컬럼으로 정렬(high→normal→low) |
| PublishTx | `ErrTxUnsupported` | 호출자 트랜잭션 안에서 INSERT |
| 영속성 | 없음 | DB 저장, `status`/`processed_at` 추적 |

## TANGO 함수 (`Funcs`)

### Publish (do)

payload를 JSON으로 직렬화해 활성 Backend에 발행한다.

| in | 타입 | 필수 | 설명 |
|---|---|---|---|
| `topic` | string | 예 | 토픽 이름 |
| `payload` | any | 예 | 메시지 본문. JSON으로 직렬화(null이면 오류) |
| `delay` | int64 | 아니오 | 전달 지연(초). memory는 무시 |
| `priority` | string | 아니오 | `"high"` / `"normal"`(기본) / `"low"`. memory는 무시 |

out 없음. Backend에 넘기는 Go context는 `toulmin.GoContext(ctx)`다.

트랜잭션: 그 Go context에 `WithTx`로 실은 트랜잭션(nil 아님)이 있으면 `Backend.PublishTx`로 그 트랜잭션 안에서 발행한다(outbox — 롤백하면 메시지도 사라진다). 없으면 지금처럼 `Backend.Publish`로 바로 발행한다. TANGO 문서는 늘 `Publish` 하나만 부르고, 트랜잭션은 호스트(생성 코드)가 Go context로 넘긴다. 맥락 키를 쓰지 않으므로 TANGO 입력·Usage는 그대로다.

에러(업무가 멈춘다):
- `Init`/`SetBackend` 전 → `ErrNotInitialized`
- 입력 누락·타입 오류
- JSON 직렬화 실패
- Backend 오류(memory는 처음 실패한 핸들러의 오류, 트랜잭션이 있으면 `ErrTxUnsupported` — 핸들러를 부르지 않는다)

구독자 없는 토픽에 발행해도 에러가 아니다.

## Go API

| 이름 | 시그니처 | 설명 |
|---|---|---|
| `Init` | `func Init(ctx context.Context, backendName string) error` | memory 백엔드로 초기화. `"memory"`가 아니면 에러(durable은 `SetBackend`) |
| `SetBackend` | `func SetBackend(b Backend)` | 외부 Backend 설치. 앞서 등록한 핸들러는 유지 |
| `Subscribe` | `func Subscribe(topic string, handler func(ctx context.Context, msg []byte) error)` | 토픽 핸들러 등록. 한 토픽의 핸들러는 등록 순서대로 호출. `Init`/`SetBackend` 뒤에 부른다 |
| `Start` | `func Start(ctx context.Context) error` | 처리 시작. Backend가 `Starter`면 그 `Start`에 위임, 아니면 ctx 취소(또는 `Close`)까지 대기 |
| `Close` | `func Close() error` | 폴링 루프 중지, `Start` 반환까지 대기, 전역 상태 해제 |
| `PublishTx` | `func PublishTx(ctx context.Context, tx any, topic string, payload any, opts ...PublishOption) error` | 호출자 트랜잭션 안에서 발행(outbox 패턴). tx는 driver 중립(`pgx.Tx`, `*sql.Tx` 등) |
| `WithTx` | `func WithTx(ctx context.Context, tx any) context.Context` | ctx에 호출자 트랜잭션을 실은 사본. 이 ctx를 품은 toulmin Context로 `Publish` do를 부르면 `PublishTx` 경로를 탄다. nil tx는 트랜잭션 없음 |
| `WithDelay` | `func WithDelay(seconds int) PublishOption` | `PublishTx` 지연 옵션 |
| `WithPriority` | `func WithPriority(p string) PublishOption` | `PublishTx` 우선순위 옵션 |
| `Backend` | interface `Publish`, `PublishTx` | 백엔드 포트 |
| `Starter` | interface `Start(ctx) error` | 자체 폴링 루프를 가진 Backend |
| `PublishConfig` | struct `Delay int`, `Priority string` | Backend가 받는 발행 옵션 |
| `PublishOption` | `func(*PublishConfig)` | 옵션 함수 타입 |

### PublishTx

비즈니스 트랜잭션과 같은 tx로 큐 INSERT를 한다. tx가 rollback되면 이벤트도 사라지고, commit되어야 폴링 worker에 보인다. "DB 반영 성공 + 이벤트 발행 실패" 불일치를 없애는 outbox 패턴이다. TANGO 업무 단계는 트랜잭션 객체를 다루지 않으므로 Go API로 둔다.

- memory 백엔드는 `ErrTxUnsupported` (동기 호출은 tx 의미를 보장할 수 없음).
- TANGO에서 부르는 `Publish` do도 Go context에 `WithTx` 트랜잭션이 있으면 이 경로를 탄다(아래 예시).
- 옵션(`WithDelay`, `WithPriority`)은 `Publish` do의 `delay`/`priority`와 같은 뜻.

### 에러

| 이름 | 조건 |
|---|---|
| `ErrNotInitialized` | `Init`/`SetBackend` 이전에 `Publish` / `PublishTx` 호출 |
| `ErrUnknownBackend` | 지원하지 않는 백엔드 이름(공개 값. 현재 `Init`은 이 값이 아닌 별도 메시지의 에러를 돌려준다) |
| `ErrTxUnsupported` | `memory` 백엔드에서 `PublishTx` 호출 |

## Durable 백엔드 포트 (원본 interface.yaml)

durable 백엔드는 다음 sqlc 쿼리로 구현한다.

```sql
CREATE TABLE fullend_queue (
    id           BIGSERIAL PRIMARY KEY,
    topic        TEXT NOT NULL,
    payload      JSONB NOT NULL,
    priority     TEXT NOT NULL DEFAULT 'normal',
    status       TEXT NOT NULL DEFAULT 'pending',  -- pending/done/failed
    created_at   TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    deliver_at   TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    processed_at TIMESTAMPTZ,
    traceparent  TEXT NOT NULL DEFAULT ''          -- W3C TraceContext
);
CREATE INDEX idx_fullend_queue_pending
  ON fullend_queue (topic, status, deliver_at) WHERE status = 'pending';

-- name: QueuePublish :exec
INSERT INTO fullend_queue (topic, payload, priority, deliver_at, traceparent)
VALUES (@topic, @payload, @priority, @deliver_at, @traceparent);

-- name: QueuePoll :many
SELECT id, topic, payload, traceparent
FROM fullend_queue
WHERE status = 'pending' AND deliver_at <= NOW()
ORDER BY
    CASE priority WHEN 'high' THEN 0 WHEN 'normal' THEN 1 ELSE 2 END,
    id
FOR UPDATE SKIP LOCKED
LIMIT 100;

-- name: QueueAck :exec
UPDATE fullend_queue SET status = @status, processed_at = NOW() WHERE id = @id;
```

## Span propagation (W3C TraceContext)

패키지 안 도우미 `extractTraceparent` / `injectTraceparent`는 ctx의 활성 span에서
[W3C `traceparent`](https://www.w3.org/TR/trace-context/) 값을 꺼내고, 저장된 값을 다시
`SpanContext`로 복원한다. durable 백엔드가 `traceparent` 컬럼에 저장·복원하면
publish → dispatch가 같은 분산 trace에 이어진다.

- 앱이 `otel.SetTracerProvider`를 부르지 않아도 안전하다 — `traceparent`는 빈 문자열이고 복원은 no-op이다.
- 전파기는 `otel.GetTextMapPropagator()`다. `propagation.TraceContext{}`를 등록하면 표준 포맷을 쓴다. `traceparent` 키만 저장하므로 다른 전파기와 충돌하지 않는다.

## 사용 예시

### TANGO 업무 단계에서 발행

Go로 쓰면 생성 코드와 같은 꼴이다:

```go
err := queue.Publish(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "topic", Value: "email.send"},
    toulmin.InSpec{Name: "payload", Path: []string{"mail"}},
    toulmin.InSpec{Name: "delay", Value: int64(1800)},
    toulmin.InSpec{Name: "priority", Value: "high"},
})
```

### tx-bound 발행 (outbox 패턴)

```go
tx, _ := pool.Begin(ctx)
defer tx.Rollback(ctx)

// ... DB 작업 ...

if err := queue.PublishTx(ctx, tx, "order.created", struct {
    OrderID int64
}{OrderID: order.ID}); err != nil {
    return err // rollback → 이벤트 유실 없음
}

if err := tx.Commit(ctx); err != nil { return err }
```

### TANGO `Publish` do를 트랜잭션 안에서

호스트가 트랜잭션을 연 뒤 `WithTx`로 Go context에 싣고, 그 context를 품은 toulmin Context(`toulmin.GoContext`가 꺼낼 수 있는 꼴)로 업무 단계를 실행한다.

```go
tx, _ := pool.Begin(reqCtx)
defer tx.Rollback(reqCtx)

ctx := hostContext{Context: queue.WithTx(reqCtx, tx), MapContext: toulmin.NewContext()}
if err := endpoint(ctx, backing); err != nil { // 안의 queue.Publish → PublishTx(tx)
    return err // rollback → 메시지도 취소
}
if err := tx.Commit(reqCtx); err != nil { return err }
```

`hostContext`는 `context.Context`와 `*toulmin.MapContext`를 품은 호스트 쪽 타입이다.

### 구독과 처리

```go
ctx := context.Background()
queue.Init(ctx, "memory")          // 또는 queue.SetBackend(durable)
defer queue.Close()

queue.Subscribe("user.registered", func(ctx context.Context, msg []byte) error {
    var ev struct{ UserID int64; Email string }
    if err := json.Unmarshal(msg, &ev); err != nil {
        return err
    }
    return handleRegistered(ev)
})

go queue.Start(ctx) // durable 백엔드면 폴링 시작
```

## 외부 의존성

- `go.opentelemetry.io/otel`, `go.opentelemetry.io/otel/propagation` — traceparent 전파
