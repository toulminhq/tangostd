# google

Google 로그인 ID 토큰 확인 do 패키지. nisabit `internal/external.FetchGoogleTokeninfo`와 `internal/googleauth.ValidateGoogleClaims`를 rule/do 꼴로 옮겼다. 검사 항목은 원본과 같다.

토큰 서명·만료 확인은 Google tokeninfo 엔드포인트에 맡기고(`FetchTokeninfo`), 돌아온 클레임은 이 서비스의 클라이언트 ID·발급자·만료·이메일 확인으로 다시 검사한다(`ValidateClaims`). 둘 다 실패는 unauthorized `errors.ServiceError`이고, 입력 누락·타입 오류만 일반 오류(500)다.

## 함수 (`Funcs`)

| 함수 | 꼴 | in | out |
|---|---|---|---|
| `FetchTokeninfo` | do | `id-token: string`, `base-url-env: string`(선택) | `tokeninfo: map[string]any` |
| `ValidateClaims` | do | `tokeninfo: map[string]any`, `client-id-env: string` | `google: map[string]any` |

### FetchTokeninfo

- JWT 모양(4096바이트 이하, 점으로 나뉜 base64url 세 덩어리)이 아니면 Google을 부르지 않고 unauthorized.
- `GET <base>/tokeninfo?id_token=<토큰>`, 5초 제한. `<base>`는 `https://oauth2.googleapis.com`이고, `base-url-env`가 가리키는 환경 변수가 있으면 그 값(로컬 모의 서버용 — 주소만 바뀌고 클레임 검사는 그대로)이다. 그 값은 `https` 주소이거나 루프백 호스트(`localhost`, `127.0.0.0/8`, `::1`)의 `http` 주소여야 한다. 아니면 부르지 않고 unauthorized이다. 상태가 200이 아니거나 본문이 1 MiB 안에서 읽히지 않으면 unauthorized이다.
- 상태 200 외, 전송 오류, 본문 디코딩 실패는 unauthorized.
- `tokeninfo` 키: `iss`, `aud`, `sub`, `email`, `email-verified`, `exp`, `name`(모두 문자열, 검사 전).

### ValidateClaims

`client-id-env`가 가리키는 환경 변수(OAuth 클라이언트 ID)를 부를 때마다 읽는다. 비어 있으면 모든 토큰을 거절한다(fail closed). 다음을 모두 만족해야 한다.

- `aud` = 클라이언트 ID
- `iss` = `accounts.google.com` 또는 `https://accounts.google.com`
- `exp`(Unix 초)가 지금보다 뒤
- `email-verified` = `"true"`(정확히)
- `sub`가 비지 않고, `email`에 `@` 앞뒤가 있고, 둘 다 255바이트 이하

판정은 toulmin 그래프(`newClaimsGraph`)다. 일반 규칙 `googleVouches`(Google이 토큰을 확인해 주었다)를 반박 규칙 `audienceMismatch`·`unexpectedIssuer`·`invalidExp`·`tokenExpired`·`emailNotVerified`·`missingIdentity`가 공격한다. 여럿이 성립하면 이 선언 순서로 앞의 것의 오류를 낸다.

`google` 키: `sub`(계정 식별자 — 이메일이 아니다), `email`(소문자), `display-name`(`name`, 없으면 이메일의 `@` 앞, 100글자로 자름).

## 주입 지점

`Init(*http.Client)` — `FetchTokeninfo`가 쓰는 HTTP 클라이언트. `nil`(기본)이면 `http.DefaultClient`. 시험은 프로세스 안에서 답하는 Transport를 넣어 네트워크를 쓰지 않는다.

## 사용 예시

```markdown
1. {id-token: 맥락["request"]["id-token"], base-url-env: "GOOGLE_TOKENINFO_BASE_URL"} 로 `google`.`FetchTokeninfo` 해서 {tokeninfo: 맥락["info"]} 에 쓴다
2. {tokeninfo: 맥락["info"], client-id-env: "GOOGLE_CLIENT_ID"} 로 `google`.`ValidateClaims` 해서 {google: 맥락["g"]} 에 쓴다
```

## 외부 의존성

표준 라이브러리(`net/http`, `encoding/json`)와 이 저장소의 `errors` 패키지만 쓴다.
