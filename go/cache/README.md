# cache

TTL 기반 키-값 캐시 — 성능을 위한 휘발성 데이터 저장.

## 개요

`tangostd/cache`는 TANGO 업무가 do로 부르는 `Set`·`Get`·`Delete`와, 그 뒤의 저장소 계약
`CacheModel`을 제공한다. 모델의 `Set`은 값을 JSON으로 직렬화해 저장하고 `Get`은 그 JSON을 `dst`로
역직렬화한다. 그래서 넣은 값이 같은 값으로 나온다(문자열 `"v"`는 `"v"`로, 따옴표 없이).
서비스 부팅 시 `cache.Init(model)`로 기본 모델을 주입하면 do 함수들이 그 모델을 쓴다.

## 모델/인터페이스 (Go API)

`CacheModel` (cache_model.go)

| 메서드 | 시그니처 | 설명 |
|---|---|---|
| Set | `Set(ctx context.Context, key string, value any, ttl time.Duration) error` | JSON 직렬화 후 저장. 기존 키는 덮어쓰기 |
| Get | `Get(ctx context.Context, key string, dst any) (found bool, err error)` | 만료 전이면 저장된 JSON을 `dst`(포인터)로 역직렬화하고 `found = true`. 미존재/만료면 `found = false`, error 없음, `dst`는 그대로. `dst`로 역직렬화되지 않으면 그 error |
| Delete | `Delete(ctx context.Context, key string) error` | 키 제거 (없어도 에러 없음) |

- `Init(model CacheModel)` — 패키지 기본 모델 주입 (default_model.go). do 함수를 부르기 전에 한 번 호출한다.
- `NewMemoryCache() CacheModel` — in-process 맵 + `sync.RWMutex`. `Get` 때 만료를 비교하는 lazy expiration, 재시작 시 소멸. 개발/시험·단일 인스턴스용.
- 백엔드는 DB가 아니어야 한다(memory, redis 등). DB 구현(postgres 등)은 두지 않는다 — DB는 yongol model이 맡는다(루트 README "DB 접근 금지").

## TANGO do

| 함수 | in | out | 동작 |
|---|---|---|---|
| `Set` | `key: string`, `value: string`, `ttl: int64` | — | `ttl`초 동안 저장 |
| `Get` | `key: string` | `value: string` | 저장한 문자열을 그대로 쓴다. 미존재/만료(캐시 미스) → `value`를 **쓰지 않는다**, error 없음. 저장된 값이 문자열이 아니면 error |
| `Delete` | `key: string` | — | 키 제거. 없어도 성공 |

꼴은 모두 `func(ctx toulmin.Context, backing toulmin.Backing) error`. 입력이 없거나 타입이
틀리면, 또는 모델이 실패하면 error를 돌려주어 업무가 멈춘다. `Init` 전에(또는 `Init(nil)` 뒤에)
부르면 panic 대신 error `"cache: model not configured (call cache.Init first)"`를 돌려준다.

캐시 미스는 오류가 아니다. `Get`이 `value`를 쓰지 않으므로 "없음"과 "빈 값(`""`)으로 저장됨"이
구별된다. 다음 단계가 그 값을 `toulmin.Arg`로 읽으면 오류가 나고(값 없음), 미스로 흐름을 나눠야
하면 문서가 `expression.IsEmpty`로 판정한다. Go `context.Context`는
`toulmin.GoContext(ctx)`로 모델에 넘긴다. `Funcs`(funcs.go)가 세 함수를 등록한다.

## 사용 예시

```go
cache.Init(cache.NewMemoryCache())

ctx := toulmin.NewContext()
err := cache.Set(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "key", Value: "user:42"},
    toulmin.InSpec{Name: "value", Value: body},
    toulmin.InSpec{Name: "ttl", Value: int64(600)},
})
err = cache.Get(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "key", Value: "user:42"},
    toulmin.OutSpec{Name: "value", Path: []string{"cached"}},
})
cached, ok := ctx.Get("cached") // 저장한 body 그대로. 미스면 ok == false
err = cache.Delete(ctx, toulmin.Backing{toulmin.InSpec{Name: "key", Value: "user:42"}})
```
