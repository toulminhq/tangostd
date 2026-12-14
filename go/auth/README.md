# auth

비밀번호 해싱/검증, 비밀번호 리셋 토큰, JWT 발급/검증, refresh token 회전·해시, 인증 쿠키를 담당하는 인증 패키지. ssac `pkg/auth`를 toulmin rule/do 꼴로 옮긴 것이다.

## 개요

로그인, 회원가입, 비밀번호 리셋, 토큰 갱신, 로그아웃 플로우에서 쓰는 업무 단계를 TANGO에서 부를 수 있는 rule/do 함수로 제공한다(`Funcs`). 비밀번호는 `bcrypt`, 리셋 토큰은 `crypto/rand`, JWT는 HS256(`golang-jwt/jwt/v5`)을 쓴다. 이 패키지는 DB에 접근하지 않고 저장소를 주입받지도 않는다. refresh token은 해시(sha256 hex)만 저장하는데, 그 저장·폐기 확인·폐기는 호출하는 TANGO op가 model 쿼리로 하고, 이 패키지는 받은 값만 처리해 토큰과 해시를 낸다(아래 "refresh 흐름"). 설정·쿠키 도우미는 평범한 Go API로 남는다.

- rule: `func(ctx toulmin.Context, backing toulmin.Backing) (float64, any)` — +1 성립, -1 불성립, 두 번째 값은 근거(실패 원인 error).
- do: `func(ctx toulmin.Context, backing toulmin.Backing) error` — error를 돌려주면 업무가 멈춘다. 출력은 호출 자리가 선언한 것만 쓴다.

## 함수 (`Funcs`)

| 이름 | 꼴 | in | out | 설명 |
|---|---|---|---|---|
| HashPassword | do | `password: string` | `hashed-password: string` | 평문 비밀번호를 bcrypt 해시로 변환 (cost = `bcrypt.DefaultCost`). 72바이트 초과 등 bcrypt 오류는 그대로 돌려준다 |
| VerifyPassword | rule | `password-hash: string` (선택), `password: string` | — | 해시와 평문이 일치하면 +1, 아니면 -1. 해시가 없거나 비면(없는 계정·비밀번호 없는 계정) `DummyHash`로 비교해 시간을 맞추고 -1, 근거 `ErrNoPasswordHash`. 그 밖의 근거는 bcrypt 오류 또는 입력 오류. `@error 401` |
| GenerateResetToken | do | — | `token: string`, `hash: string` | `NewOpaqueToken`과 같다(ssac `@func generateResetToken` 이름 유지) |
| NewOpaqueToken | do | — | `token: string`, `hash: string` | 32바이트 난수 hex 불투명 토큰(64자)과 그 SHA-256 hex(`crypto.HashToken`과 같은 값). 재설정·인증·2단계 대기·재인증 토큰용, 저장은 해시만 |
| IssueToken | do | `claims: any` (선택) | `access-token: string`, `expires-at: time.Time` | claims + `exp`(now + `AccessTTL`)로 HS256 액세스 토큰 서명 |
| RefreshToken | do | `claims: any` (선택) | `refresh-token: string`, `expires-at: time.Time`, `hash: string` | 같은 방식으로 `RefreshTTL` 리프레시 토큰(`typ` = `refresh`) 서명. `hash`는 그 토큰의 sha256 hex(`HashRefreshToken`과 같은 값). 저장하지 않는다 — 발급하는 op가 `hash`·`expires-at`을 model로 저장한다 |
| HashRefreshToken | do | `token: string` | `hash: string` | refresh token의 sha256 hex(64자). Logout op가 받은 refresh token을 이것으로 해시해 model로 폐기한다 |
| VerifyToken | do | `token: string` | `claims: map[string]any` | HS256 서명·만료 검증 후 claim 집합을 낸다(JSON 숫자는 정수면 int64 — 2^53 넘는 ID도 정확히, 아니면 float64). 실패는 오류로 멈춘다 |
| RefreshRotate | do | `refresh-token: string` | `claims: map[string]any`, `old-hash: string`, `access-token: string`, `refresh-token: string`, `refresh-hash: string`, `expires-at: time.Time` | 저장소 없는 순수 함수. 서명·만료·`typ` = `refresh`를 검증하고(실패는 멈춤) 같은 claims(토큰의 `exp`·`jti`·`typ`는 뺀다)로 새 access·refresh 토큰에 서명한다. `claims`는 VerifyToken과 같은 숫자 규칙, `old-hash`는 받은 토큰의 해시, `refresh-hash`는 새 refresh 토큰의 해시, `expires-at`은 새 refresh 토큰의 만료. 폐기 확인·저장은 호출 op가 model로 한다. `@error 401` |

`claims`는 JSON 태그를 단 구조체나 맵 등 JSON 객체로 마샬되는 값이면 된다. 서명·검증·refresh 회전 모두 숫자를 json.Number로 다뤄 2^53을 넘는 정수 ID도 잃지 않는다. 객체가 아닌 값은 오류다. 서명 비밀은 매 호출 `os.Getenv(Config.SecretEnv)`에서 읽는다(비밀 교체에 재설정 불필요). `SecretEnv` 미설정, 빈 비밀, TTL ≤ 0은 오류다. 검증은 HS256만 받아 alg 혼동·`alg=none` 공격을 막는다. 서명하는 모든 토큰에는 `exp`와 함께 무작위 `jti`(16바이트 hex)가 들어가 같은 claims·같은 초에 발급해도 토큰이 다르다(저장하는 refresh 해시가 겹치지 않는다).

## Go API

| 이름 | 설명 |
|---|---|
| `Config`, `Configure(Config)` | `SecretEnv`, `AccessTTL`, `RefreshTTL`, `Mode`(`cookie`/`bearer`/`hybrid`, 빈 값은 bearer), `CookieAttrs`. 부팅 때 한 번 부른다(last-write-wins) |
| `CookieAttrs` | 쿠키 이름(기본 `__Host-access_token`/`__Secure-refresh_token`), `SameSite`(기본 Lax), 쿠키 TTL(0이면 Config의 TTL) |
| `SetAuthCookies(c *gin.Context, access, refresh string)` | HttpOnly·Secure·SameSite 쿠키 발급. access는 `Path=/`, refresh는 `Path=/auth/refresh`. bearer·빈 모드는 no-op |
| `ClearAuthCookies(c *gin.Context)` | 같은 Path로 Max-Age=-1 삭제 쿠키 발급. bearer·빈 모드는 no-op |
| `ExtractAccessFromCookie(c)`, `ExtractRefreshFromCookie(c)` | 요청 쿠키에서 토큰을 꺼낸다(없으면 `""`) |
| `ErrNoPasswordHash` | `VerifyPassword`가 해시 없음일 때 내는 근거 |
| `DummyHash` | 타이밍 공격 방어용 bcrypt 더미 해시 상수 |

### DummyHash

로그인 흐름에서 이메일 조회가 미스(사용자 없음)했을 때도 공격자가 제출한 비밀번호를 `DummyHash`에 대해 `VerifyPassword`로 한 번 돌리는 용도. 두 분기(사용자 존재 / 부재) 모두 약 60ms의 bcrypt 비용을 지불하게 만들어, 응답 시간 차이로 이메일 존재 여부를 유추하는 공격을 차단한다. 해시의 평문은 도달 불가능한 센티넬이라 실제 사용자 입력과는 절대 일치하지 않는다.

주의: cost factor(`bcrypt.DefaultCost`)를 바꿀 경우, 두 분기의 타이밍 대칭이 깨지지 않도록 `DummyHash`도 함께 재생성해야 한다.

## 사용 예시

부팅:

```go
auth.Configure(auth.Config{
    SecretEnv:  "JWT_SECRET",
    AccessTTL:  15 * time.Minute,
    RefreshTTL: 168 * time.Hour,
    Mode:       "cookie",
})
```

### refresh 흐름 (TANGO op가 지휘한다)

auth 함수는 받은 값만 처리한다. refresh token 해시의 저장·폐기는 op가 model 쿼리로 하고, 그 쿼리는 features `data`에 드러난다.

- 로그인: `IssueToken` → `RefreshToken`(`refresh-token`, `expires-at`, `hash`) → model로 `hash`·`expires-at`(필요하면 사용자 ID) 저장.
- 갱신: `RefreshRotate`(`claims`, `old-hash`, `access-token`, `refresh-token`, `refresh-hash`, `expires-at`) → model로 "`old-hash`의 폐기 안 된·만료 안 된 행을 폐기하고 돌려주는" 쿼리 → 행이 없으면 401(폐기된 토큰의 재사용 포함. 재사용 때 같은 사용자의 토큰을 모두 폐기하려면 그것도 model 쿼리로) → model로 `refresh-hash`·`expires-at` 저장.
- 로그아웃: `HashRefreshToken`(`token` → `hash`) → model로 그 행 폐기(이미 폐기·없음도 성공).

Go에서 rule/do 직접 호출:

```go
ctx := toulmin.NewContext()

err := auth.HashPassword(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "password", Value: "s3cret"},
    toulmin.OutSpec{Name: "hashed-password", Path: []string{"hash"}},
})

hash, _ := ctx.Get("hash")
v, why := auth.VerifyPassword(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "password-hash", Value: hash},
    toulmin.InSpec{Name: "password", Value: "s3cret"},
})
// v == 1 → 일치, v == -1 → 불일치(why 는 원인 error)

err = auth.IssueToken(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "claims", Path: []string{"user"}},
    toulmin.OutSpec{Name: "access-token", Path: []string{"access"}},
    toulmin.OutSpec{Name: "expires-at", Path: []string{"access-exp"}},
})
```

## 외부 의존성

- `golang.org/x/crypto/bcrypt` — 비밀번호 해싱/검증
- `github.com/golang-jwt/jwt/v5` — JWT 서명/검증
- `github.com/gin-gonic/gin` — 쿠키 도우미
- `crypto/rand`, `crypto/sha256`, `encoding/hex`, `encoding/json` (표준 라이브러리)
