# tangstd — TypeScript

[tangstd](../README.md)의 TANGDOWN 표준 함수 모음을 TypeScript로 이식했습니다. 업무 문서가 호출하는 규칙과 동작은 [tangine](https://github.com/tangine/tangine) TypeScript 엔진에서 실행합니다. 원본은 `../go/`의 Go 모듈입니다. 등록명(`"F"`)과 Usage의 kebab-case 입출력명이 같아서 두 언어 모두 같은 TANGDOWN 문서를 사용합니다.

## 설치

개발 시 로컬 tangine(`"tangine": "file:../../tangine/ts"`)을 참조합니다.

```bash
cd ts
npm install
npm test        # vitest
npm run build   # tsc → dist/ (build ../../tangine/ts first: its dist/ supplies the "tangine" types)
```

Go 패키지별로 `tangstd/expression`, `tangstd/auth`, `tangstd/response` 등의 하위 경로를 내보냅니다.

## 사용법

```typescript
import { newContext, InSpec, OutSpec } from "tangine"
import { IsAtLeast } from "tangstd/expression"
import { HashPassword } from "tangstd/auth"

const ctx = newContext()
ctx.set("user", { age: 20 })
const [verdict, fact] = IsAtLeast(ctx, [
  new InSpec({ name: "value", path: ["user", "age"] }),
  new InSpec({ name: "target", value: 19 }),
])

HashPassword(ctx, [
  new InSpec({ name: "password", value: "secret" }),
  new OutSpec({ name: "hashed-password", path: ["user", "password-hash"] }),
])
```

Go와 같은 함수 계약을 사용합니다.

| 종류 | 시그니처 |
|---|---|
| rule | `(ctx: Context, specs: Specs) => [number, unknown]` — 판정만 담당 |
| do | `(ctx: Context, specs: Specs) => void \| Promise<void>` — 실패하면 예외 발생. HTTP 상태가 있으면 `tangstd/errors`의 `ServiceError` 사용 |

각 패키지는 `Funcs: Registry`(`{ fn, kind, usage }`)를 내보내고 테스트에서 tangine의 `registryCheck`로 검증합니다.

## Go와의 차이

- 동작은 `error`를 반환하는 대신 예외를 던집니다. 네트워크나 파일 입출력(S3, SMTP, Google, `jose`의 JWT, `sharp` 이미지)은 `async`로 처리해 Promise를 반환합니다.
- 실행 시점에 함수 시그니처가 없으므로 `FuncEntry`에 `kind` 필드(`FuncKind.Rule` / `FuncKind.Do`)를 둡니다. `registryCheck`는 패키지의 `.ts` 소스를 읽습니다.
- `number`는 정수면 `int64`, 그 외에는 `float64`로 봅니다. `float64` 입력은 모든 숫자를 받습니다. 2^53을 넘는 ID는 `bigint`나 문자열을 쓰세요.
- nil은 `null`이며 `optArg`는 Go의 제로값 대신 `null`을 반환합니다.
- `[]byte`는 `Uint8Array`, `time.Time`은 `Date`, `map[string]any`는 일반 객체입니다. 필드와 메서드는 camelCase입니다. 클래스 인스턴스의 `ctx` 경로는 Go처럼 대소문자 구분 없이 Go 필드명과 대조합니다.
- 생성자 `NewX`는 `newX`, `Init`/`Configure`는 `init`/`configure`, `errors.New`는 `newError`입니다.
- 테스트가 확인하는 오류 메시지는 Go를 따르지만 일부 `%T`와 `%q` 출력은 다릅니다.

## 실행 시 차이

- `authz.init(policy, ownerships)`로 신뢰하는 동기 `RuleFunc`을 등록합니다. `authz.Check`는 `action`, `resource`와 선택 입력의 타입을 검사하고 원래 맥락과 specs를 전달합니다. 오류 근거 없는 숫자 `+1`만 허용합니다. 정책 누락, 예외, 잘못된 결과, 불리언, 부분 점수는 거부합니다. `DISABLE_AUTHZ=1`은 권한 검사를 생략합니다. 비활성 상태에서 초기화하면 소유권 메타데이터만 저장하므로 검사를 켜기 전 다시 초기화하세요.
- `mail.SendTemplateEmail`, `SendAccountMail`, `SendSecurityNotice`는 중첩 필드를 포함한 Go식 점과 필드 치환을 지원합니다. HTML 삽입은 텍스트 영역만 가능하며 특수 문자를 이스케이프합니다. 지원하지 않는 동작이나 위치는 예외를 일으킵니다. Go 템플릿 함수와 제어문은 쓸 수 없습니다.
- `expression.MatchesPattern`은 JavaScript 유니코드 정규식을 사용합니다. ECMAScript와 Go RE2에 모두 맞는 패턴을 쓰세요. JavaScript는 RE2의 선형 실행 시간을 보장하지 않습니다.
- `expression.Each`는 `item`만 있는 새 맥락에서 콜백을 호출합니다. 별도의 TANGEUL `for each` 구문에서는 부모 맥락 필드를 읽을 수 있습니다.
- [공통 TANGDOWN 예제](../../tangbiz/tangdown/bizdemo/)에 업무 흐름이 있습니다. 사안마다 결론은 하나입니다. `CalculateDiscount`로 개별 할인을 계산하고 `SumDiscounts`로 적용액을 더한 뒤 `CapDiscount`로 한도를 적용합니다. `ClassificationExceeds`에는 범주와 임계값을, `HasApprovalRole`에는 역할을 줍니다.
- `session.Get`은 `found`와 `value`를 기록합니다. 키가 없거나 만료됐으면 false와 빈 문자열입니다.

## 이식하지 않은 기능

- `pgtypex`의 pgx `pgtype` 값 변환(Go/pgx 전용)
- net/http 미들웨어 `policy.Guard`, `moderate.Guard`/`ExtractFunc`, `feature.Inject`/`Require`/`ActiveFeatures`
- `auth`의 gin 쿠키 도구
- `redact.ReplaceAttr`(`log/slog` 훅). `Redacted`와 `DefaultKeys`는 이식했습니다.
- `queue`의 traceparent 도구(`@opentelemetry/core` 필요)

## 라이선스

MIT. [LICENSE](LICENSE)를 참고하세요.
