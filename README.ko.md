# tangostd

[![version](https://img.shields.io/badge/version-0.10.0-blue)](https://github.com/toulminhq/tangostd/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow)](https://opensource.org/licenses/MIT)

[English](README.md)

TANGO 표준 함수 패키지. [toulmin](https://github.com/toulminhq/toulmin) 엔진 위에서 TANGO 업무 문서가 부르는 rule·do 함수와 그 Go API를 모았다. 엔진 코어(`toulmin` 패키지)는 toulmin 저장소에 남아 있다.

- 모듈: `github.com/toulminhq/tangostd/go`
- Go 패키지는 `go/` 폴더 바로 아래에 있다. 예: `github.com/toulminhq/tangostd/go/expression`. 다른 언어 구현은 `ts/`·`py/`·`c/`·`rust/` 폴더에 둔다. 실행 의존성은 언어별 README에 적는다.
- toulmin `go/pkg/`(커밋 `10d098f`)에서 옮겼다.

TANGO 문서는 `tangostd/<패키지>`를 쓴다. Go 생성기는 아래 표에 따라 `github.com/toulminhq/<모듈>/go/<패키지>`로 변환한다. Go 소스 분석은 별도 라이브러리 `tangoast/go`가 담당한다.

| Go module | Packages |
|---|---|
| tangostd | expression, diagnostic, text, errors, image |
| tangomodel | file, storage, session, cache, pgtypex |
| tangoauth | auth, authz, mfa, crypto, redact |
| tangoweb | response, client, pagination |
| tangobiz | approve, moderate, price, policy, state, feature |
| tangoinfra | google, mail, queue, config |

## 함수 규격

이 아래 모든 패키지의 rule·do 함수는 이 규격을 따른다. 새 함수도 같다.

| 종류 | 시그니처 | 하는 일 |
|---|---|---|
| rule | `func(ctx toulmin.Context, backing toulmin.Backing) (float64, any)` | 판정만 한다. 맥락을 읽기만 하고 쓰지 않는다. 판정값은 [-1, 1](양수 = 성립), 둘째 값은 근거(evidence) |
| do | `func(ctx toulmin.Context, backing toulmin.Backing) error` | 실행한다. 선언한 출력만 맥락에 쓴다. 실패는 `error`(HTTP 의미가 있으면 `errors.ServiceError`) |

- **입력**: 필수는 `toulmin.Arg[T](ctx, backing, "이름")`(없음·경로 없음·풀리지 않는 `CtxRef`·nil은 오류), 선택은 `toulmin.OptArg[T]`(없음·nil은 0값). nil이 뜻 있는 값인 필수 입력(`expression.Equals`·`IsEmpty` 같은 비교 피연산자)은 `Backing.Get`으로 읽는다. 값은 `InSpec{Name, Value}`로 오고, 맥락 참조(`InSpec{Path}`, 값 안 어디든 `toulmin.CtxRef{Path}`)는 읽는 시점에 풀린다.
- **출력**: `backing.Set(ctx, "이름", v)`. 실제 맥락 경로는 호출하는 쪽의 `OutSpec{Name, Path}`가 정한다.
- **맥락 키를 하드코딩하지 않는다.** 모든 입출력은 specs로 받는다. 예외는 `response` 패키지 함수가 `"response"`(`response.CtxKey`)에 쓰는 것뿐이다.
- **등록**: 패키지마다 `var Funcs = toulmin.Registry{"F": {Fn: F, Usage: …}}` 하나(R1·R3). export한 rule·do는 모두 `Funcs`에 있어야 하고, `Funcs`에 있는 것만 TANGO에서 부를 수 있다(R2, `Registry.Check`가 검사).
- **Usage**: YAML `in:`/`out:`에 이름 → Go 타입. 이름은 소문자 kebab-case(`password-hash`). `in:`에 `"*": any`(`toulmin.WildcardName`) 하나만 두면 아무 입력 이름이나 받는다.
- **값 반환 함수 `(any, error)`는 쓰지 않는다.** 결과는 do의 출력으로 낸다. rule은 `(float64, any)`다. 옛 `(bool, any)` 꼴은 deprecated이며 다음 정리 때 제거한다.
- **대상이 없을 때**(만료 포함) do는 아래 규칙 하나를 따른다. "있는가"는 do가 아니라 rule이 판정한다.

| 종류 | do | 대상이 없을 때 |
|---|---|---|
| 삭제 | `file.Delete`, `storage.DeleteFile`, `session.Delete`, `cache.Delete` | 성공(멱등) |
| 자원 조회 | `file.Download`, `session.Get` | 404 `*errors.ServiceError`(code `not_found`). 출력은 쓰지 않는다 |
| 캐시 조회 | `cache.Get` | 오류가 아니다. 출력을 쓰지 않는다. 그래서 "없음"과 빈 값이 구별된다. 다음 단계가 그 값을 `Arg`로 읽으면 오류이고, 흐름을 나눌 때는 문서가 `expression.IsEmpty`로 판정한다 |

## DB 접근 금지

DB는 yongol model(TANGO이 부름)이 맡는다. tangostd 함수는 DB에 접근하지 않고, DB를 감싼 저장소를 주입받지 않는다. 파일·세션·캐시·큐 같은 기반 I/O의 백엔드는 DB가 아니어야 한다. 루트 시험이 이를 지킨다: `TestNoDBImport`(시험 파일이 아닌 코드가 직접 또는 저장소 안 패키지를 거쳐 `database/sql`·`github.com/jackc/pgx`(값 변환 `pgx/v5/pgtype` 제외)·`github.com/lib/pq`를 import하지 않는다), `TestNoDBContract`(어떤 `interface.yaml`에도 SQL 포트·canonical DDL/쿼리·SQL 문·postgres 구현 계약이 없다).

## 판정 패키지

toulmin 코어 위에 도메인별 rule 함수와 Spec 타입을 제공하는 프레임워크.

| 패키지 | 도메인 | 핵심 API | Spec 타입 |
|---|---|---|---|
| `policy` | 접근 제어 (인증, 인가, IP, Rate limit) | `Guard` (net/http 미들웨어) | `RoleSpec`, `OwnerSpec`, `IPListSpec`, `HeaderSpec` |
| `state` | 상태 전이 (FSM) | `Machine.Can`, `Mermaid()` | `OwnerSpec`, `ExpirySpec` |
| `approve` | 다단계 결재 | `Flow.Evaluate` | `ApproverSpec`, `ThresholdSpec` |
| `price` | 할인 판정 (쿠폰, 멤버십) | `Pricer.Evaluate` | `DiscountSpec`, `MemberSpec`, `BulkOrderSpec` |
| `feature` | 피처 플래그 (롤아웃, 토글) | `Flags.IsEnabled` | `AttributeSpec`, `PercentageSpec`, `RegionSpec` |
| `moderate` | 콘텐츠 모더레이션 (혐오, 스팸) | `Moderator.Review` | `ClassifierSpec`, `TrustScoreSpec`, `MinPostsSpec` |

## 런타임 패키지 (ssac `pkg/`에서 포팅)

ssac 런타임을 rule/do 꼴로 포팅한 패키지. TANGO에서 부를 수 있는 함수는 패키지마다 `var Funcs toulmin.Registry`에 있는 것뿐이다(R2). 인자·출력은 `toulmin.InSpec`/`OutSpec`으로 넘기고 함수는 `toulmin.Arg`·`OptArg`·`Backing.Get`으로 읽고 `Backing.Set`으로 쓴다. Usage(YAML `in:`/`out:`, kebab-case 이름 → Go 타입)는 각 `funcs.go`에 있다. `in:`에 이름 대신 `"*": any` 하나만 두면 와일드카드다 — 아무 입력 이름이나 받으므로 tango은 그 함수의 인자 이름을 대조하지 않는다(`response.JSON`).

| 패키지 | rule | do | Go API |
|---|---|---|---|
| `auth` | `VerifyPassword` | `HashPassword`, `GenerateResetToken`, `NewOpaqueToken`, `IssueToken`, `RefreshToken`, `HashRefreshToken`, `VerifyToken`, `RefreshRotate` | `Configure`, 쿠키 도우미 |
| `authz` | `Check` | — | `Init`, `Ownerships`, `OwnershipMapping` |
| `cache` | — | `Set`, `Get`, `Delete` | `Init`, `CacheModel`, `NewMemoryCache` |
| `session` | — | `Set`, `Get`, `Delete` | `Init`, `SessionModel`, `NewMemorySession` |
| `client` | — | `Describe` | — |
| `config` | — | — | `Get`, `MustGet` |
| `crypto` | `VerifyOTP` | `Encrypt`, `Decrypt`, `GenerateOTP`, `HashToken` | — |
| `expression` | `CountExceeds`, `HasDuplicates`, `HasKey`, `IsEmpty`, `IsNotEmpty`, `Equals`, `NotEquals`, `EqualsIgnoreCase`, `NotEqualsIgnoreCase`, `IsIn`, `IsNotIn`, `IsGreaterThan`, `IsNotGreaterThan`, `IsLessThan`, `IsNotLessThan`, `IsAtLeast`, `IsNotAtLeast`, `IsAtMost`, `IsNotAtMost`, `IsTrue`, `IsNotTrue` | — | — |
| `errors` | — | `Response` | `ServiceError`, `New`, `Wrap`, `WithDetails` |
| `file` | — | `Upload`, `Download`, `Delete` | `Init`, `FileModel`, `NewLocalFile`, `NewS3File` |
| `google` | — | `FetchTokeninfo`, `ValidateClaims` | `Init` |
| `image` | — | `Thumbnail`, `OgImage` | — |
| `mail` | — | `SendEmail`, `SendTemplateEmail`, `SendAccountMail`, `SendSecurityNotice` | — |
| `mfa` | — | `NewTotpSecret`, `CheckTotp`, `GenerateBackupCodes`, `HashBackupCode` | — |
| `pagination` | — | — | `Page[T]`, `Cursor[T]` |
| `pgtypex` | — | — | `ToPg*`, `FromPg*`, `IsNilPg*`, `UUIDToString` |
| `queue` | — | `Publish` | `Init`, `SetBackend`, `Subscribe`, `Start`, `Close`, `PublishTx`, `WithTx` |
| `response` | — | `JSON`, `JSONStatus`, `NoContent`, `Redirect`, `File`, `Cookie`, `ClearCookie`, `Header` | `Value`, `FileData`, `Kind`, `From` |
| `redact` | — | — | `ReplaceAttr`, `DefaultKeys` |
| `storage` | — | `UploadFile`, `DeleteFile`, `PresignURL` | — |
| `text` | — | `GenerateSlug`, `SanitizeHTML`, `TruncateText` | — |

패키지별 자세한 설명은 각 패키지의 `README.md`에 있다.

## toulmin 의존과 release 절차

개발 중에는 `go.mod`의 `replace`가 toulmin 로컬 체크아웃을 가리킨다.

```
require github.com/toulminhq/toulmin/go v0.10.0
replace github.com/toulminhq/toulmin/go => /home/parkjunwoo/6-github/toulminhq/toulmin/go
```

release할 때는 다음 순서로 정리한다.

1. toulmin에서 tangostd가 쓰는 코어 변경을 푸시하고 Go 서브모듈 태그 `go/vX.Y.Z`를 단다(모듈이 `go/` 아래에 있으므로 태그에 `go/` 접두사가 필요하다).
2. tangostd `go.mod`에서 `replace` 줄을 지우고 `require github.com/toulminhq/toulmin/go`를 그 태그 버전으로 바꾼다.
3. `go mod tidy` 후 `go build ./...`, `go vet ./...`, `go test ./...`를 통과시킨다.
4. tangostd를 `vX.Y.Z`로 태그한다. README.md·README.ko.md의 version 배지를 함께 올린다.

## 라이선스

MIT. [LICENSE](LICENSE), 외부 의존성은 [NOTICE](NOTICE).
