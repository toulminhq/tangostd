# session

TTL 기반 키-값 세션 저장소 — 로그인/장바구니 등 사용자 상태 보관.

## 개요

`tangostd/session`은 TANGO 업무가 do로 부르는 `Set`·`Get`·`Delete`와, 그 뒤의 저장소 계약
`SessionModel`을 제공한다. 구조는 `tangostd/cache`와 같지만 의미가 다르다: 캐시는 "성능용
휘발성", 세션은 "사용자에 귀속된 상태"다. 그래서 모델·생성자가 따로 있어 두
저장소를 서로 다른 백엔드로 운영할 수 있다.

## 모델/인터페이스 (Go API)

`SessionModel` (session_model.go)

| 메서드 | 시그니처 | 설명 |
|---|---|---|
| Set | `Set(ctx context.Context, key string, value any, ttl time.Duration) error` | `value any` — 구조체/맵도 받아 JSON 직렬화 |
| Get | `Get(ctx context.Context, key string, dst any) (found bool, err error)` | 저장된 JSON을 `dst`(포인터)로 역직렬화하고 `found = true`. 미존재/만료면 `found = false`, error 없음, `dst`는 그대로. `dst`로 역직렬화되지 않으면 그 error |
| Delete | `Delete(ctx context.Context, key string) error` | 키 제거 (없어도 에러 없음) |

- `Init(model SessionModel)` — 패키지 기본 모델 주입 (default_model.go). do 함수를 부르기 전에 한 번 호출한다.
- `NewMemorySession() SessionModel` — in-process 맵 + `sync.RWMutex`, lazy expiration, 재시작 시 소멸.
- 백엔드는 DB가 아니어야 한다(memory, redis 등). DB 구현(postgres 등)은 두지 않는다 — DB는 yongol model이 맡는다(루트 README "DB 접근 금지").

do의 `value`는 `string`이지만 모델의 `Set`은 `value any`를 받는다. Go 코드에서 구조체를
저장하려면 주입한 모델을 직접 부르고, 읽을 때도 같은 꼴의 `dst`로 `Get`한다. `Set`의 JSON 직렬화와
`Get`의 역직렬화가 짝을 이루므로 넣은 값이 같은 값으로 나온다(문자열 `"v"`는 `"v"`로, 따옴표 없이).

## TANGO do

| 함수 | in | out | 동작 |
|---|---|---|---|
| `Set` | `key: string`, `value: string`, `ttl: int64` | — | `ttl`초 동안 저장 |
| `Get` | key: string | value: string, found: bool | 저장된 빈 문자열도 found=true. 미존재·만료는 found=false와 빈 문자열. 저장소·디코딩 오류는 전파한다 |
| `Delete` | `key: string` | — | 키 제거. 없어도 성공 |

꼴은 모두 `func(ctx toulmin.Context, backing toulmin.Backing) error`. 입력이 없거나 타입이
틀리면, 또는 모델이 실패하면 error를 돌려주어 업무가 멈춘다. `Init` 전에(또는 `Init(nil)` 뒤에)
부르면 panic 대신 error `"session: model not configured (call session.Init first)"`를 돌려준다. Go `context.Context`는
`toulmin.GoContext(ctx)`로 모델에 넘긴다. `Funcs`(funcs.go)가 세 함수를 등록한다.

## 사용 예시

```go
session.Init(session.NewMemorySession())

ctx := toulmin.NewContext()
err := session.Set(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "key", Value: sid},
    toulmin.InSpec{Name: "value", Value: tokenJSON},
    toulmin.InSpec{Name: "ttl", Value: int64(3600)},
})
err = session.Get(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "key", Value: sid},
    toulmin.OutSpec{Name: "value", Path: []string{"sess"}},
    toulmin.OutSpec{Name: "found", Path: []string{"present"}},
})
// 없거나 만료되면 found=false. 거절 여부는 업무에서 결정한다.
err = session.Delete(ctx, toulmin.Backing{toulmin.InSpec{Name: "key", Value: sid}})
```
