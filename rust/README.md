# tangostd — Rust

Go 표준 함수 모음 tangostd(`../go`)의 Rust 이식판입니다.
[toulmin](https://github.com/toulminhq/toulmin) Rust 엔진을 사용합니다. 버전 0.10.0.

## 설치

개발 시 로컬 toulmin(`../../toulmin/rust`)을 경로 의존성으로 사용합니다.

```toml
[dependencies]
tangostd = { path = "../tangostd/rust" }
toulmin = { path = "../toulmin/rust" }
```

테스트는 다음과 같이 실행합니다.

```sh
cargo test
```

## 사용법

Go 패키지별로 같은 이름의 모듈(`tangostd::expression`, `tangostd::auth` 등)을 제공합니다. 규칙과 동작은 `(ctx: &dyn Context, specs: &[Rc<dyn Spec>])`를 받습니다.

- 규칙은 판정과 근거를 `Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`로 반환합니다.
- 동작은 `Result<(), Box<dyn Error>>`를 반환합니다.

Go 함수명을 snake_case로 바꿉니다. 모듈의 `FUNCS`는 Go 이름과 Usage 문자열을 유지해 TANGO 문서의 호출명이 같습니다. `FUNCS.check(dir)`은 Go의 `Registry.Check`처럼 공개 규칙과 동작의 등록 여부를 검사합니다.

```rust
use std::rc::Rc;
use toulmin::{Context, InSpec, MapContext, OutSpec, Spec};

let ctx = MapContext::new();
let specs: Vec<Rc<dyn Spec>> = vec![
    Rc::new(InSpec { name: "text".into(), value: Rc::new("Hello World".to_string()), ..Default::default() }),
    Rc::new(OutSpec { name: "slug".into(), path: vec!["slug".into()] }),
];
tangostd::text::generate_slug(&ctx, &specs).unwrap();
assert_eq!(ctx.get("slug").unwrap().downcast_ref::<String>().unwrap(), "hello-world");

let value: Vec<Rc<dyn Spec>> =
    vec![Rc::new(InSpec { name: "value".into(), value: Rc::new(String::new()), ..Default::default() })];
let (verdict, _evidence) = tangostd::expression::is_empty(&ctx, &value).unwrap();
assert_eq!(verdict, 1.0);
assert!(tangostd::expression::FUNCS.0.contains_key("IsEmpty"));
```

## 컬렉션과 정책 규칙

`expression`은 `CountExceeds`, `HasKey`, `HasDuplicates`, `MatchesPattern`과
`Each` 동작을 제공합니다. 조건 입력에 문제가 있으면 −1과 오류 근거를 반환합니다.
패턴은 Rust 정규식 문법을 씁니다. `Each`는 `toulmin::DoFn` 콜백을 받아
새 맥락에 현재 `item`만 전달합니다. 콜백에서 오류가 발생하면 즉시 반복을 멈추고
항목 인덱스를 함께 반환합니다.

TANGO 사안마다 주장 하나를 평가합니다. [공통 업무 예제](../../tangobiz/tango/bizdemo)에서
결재, 접근, 기능 플래그, 상태 전이, 콘텐츠 검토, 가격 계산을 확인하세요.
최고경영자 예외에는 `HasApprovalRole`의 역할로 `ceo`를 지정합니다. `ClassificationExceeds`는
범주와 임계값을 받아 초과 여부를 검사합니다. 가격 계산에서 `CalculateDiscount`는
맵 또는 null 항목을 기록하고 `SumDiscounts`는 순서대로 합산합니다.
`CapDiscount`는 총액 한도와 기준 가격을 적용합니다.

### 권한 검사

시작할 때 `authz::init(Some(host_rule), ownerships)`에 신뢰하는
`toulmin::RuleFn`을 등록합니다. 호출자가 소유권 조회를 제공합니다.
`authz::check`는 `action`, `resource`, 선택값 `resource-id`와 `owners`를 검증한 뒤
원래 맥락과 specs를 이 함수에 전달합니다. 오류 없이 정확히 +1인 경우만 허용합니다.
반환된 오류나 `Box<dyn Error>` 형식의 오류 근거가 있으면 거부합니다.
초기화 누락과 입력 오류도 거부합니다.
`None`을 전달하면 이전 규칙을 지우고 `DISABLE_AUTHZ=1`인 경우를 제외하고 초기화에 실패합니다.
이 설정은 검증과 호스트 함수 호출을 건너뜁니다.
검사를 건너뛰는 동안 등록한 규칙은 검사를 재개할 때 적용됩니다.

## 값 타입

| Go | Rust |
|---|---|
| `nil` | `()` |
| `string` | `String` |
| `int`, `int64` | `i64`. 각 모듈 문서에 표시된 일부 맥락 값은 Go `int`를 `isize`로 표현합니다. |
| `float64` | `f64` |
| `map[string]any` | `HashMap<String, Rc<dyn Any>>` |
| `[]any` | `Vec<Rc<dyn Any>>` |
| `time.Time` | `std::time::SystemTime` |
| `error` | `Box<dyn Error>`. HTTP 관련 오류는 `errors::ServiceError`입니다. |

## 라이브러리

| 용도 | 크레이트 |
|---|---|
| JWT (auth) | `jsonwebtoken`(순수 Rust 암호화 백엔드) |
| 비밀번호 해시(auth) | `bcrypt` |
| HTTP 클라이언트(google) | `ureq`(native-tls) |
| S3(file, storage) | `rust-s3`(동기, native-tls) |
| SMTP (mail) | `lettre` |
| TOTP (mfa) | `totp-rs` |
| AES-GCM, SHA, HMAC (crypto, mfa, auth) | `aes-gcm`, `sha2`, `sha1`, `hmac` |
| HTML 정제와 슬러그(text) | `ammonia`, `slug` |
| 이미지(image) | `image` |
| JSON, 난수, 인코딩, 로깅 | `serde_json`, `rand`, `base64`, `hex`, `log` |
| 정규식(MatchesPattern과 NoDB 시험) | `regex` |

## Go와의 차이

- Go `context.Context`에 해당하는 인자를 모델이나 백엔드에서 받지 않습니다. `queue::start`는 중단용 `Receiver<()>`를 받습니다.
- `mail` 템플릿은 Go 형식(`{{.name}}`) 대신 `{name}`과 `{a.b}`를 사용합니다. 중괄호 자체는 `{{`와 `}}`로 표기합니다. 키가 없으면 오류가 발생하며 삽입값은 모두 HTML 이스케이프합니다. `html/template`보다 문맥 구분이 제한적입니다.
- toulmin Rust 경로는 맵만 순회합니다. 경로로 접근하는 값(`moderate`의 채널과 사용자 등)은 `HashMap<String, Rc<dyn Any>>`로 전달합니다.
- Rust에서는 `()`만 nil로 취급합니다.
- `file` 로컬 백엔드는 사용 전에 심볼릭 링크 경로 이탈을 검사합니다. Go `os.Root`는 이를 원자적으로 처리합니다. S3 백엔드는 객체 전체를 메모리에 읽습니다.
- `storage`는 환경 변수 키, `AWS_PROFILE`, 기본 프로필 순서로 자격 증명을 확인하며 IMDS는 조회하지 않습니다.
- `google`은 제한 시간 5초의 패키지 단위 `ureq` 에이전트를 사용합니다. `Init(*http.Client)`는 없습니다.
- `redact`의 slog `ReplaceAttr`은 `(key, value)`를 받습니다.
- `queue::Backend`는 Go 타입 단언 `b.(Starter)` 대신 기본 메서드 `as_starter()`를 제공합니다.
- Usage 문자열은 Go 타입명(`int64`, `time.Time` 등)을 유지합니다.

## 이식하지 않은 기능

- `pgtypex`는 Go 생성 코드의 pgx 값 변환 도구로 규칙과 동작이 없습니다.
- net/http와 gin 관련 기능
  - `policy`의 `Guard`, `GuardDebug`, `ContextFunc`
  - `feature`의 `Inject`, `Require`, `ActiveFeatures`
  - `moderate`의 `Guard`, `ExtractFunc`
  - `auth`의 쿠키 도구와 `CookieAttrs`
- `queue`:
  - `WithTx`와 `Publish`의 트랜잭션 분기. 대신 `publish_tx`를 직접 호출합니다.
  - OpenTelemetry traceparent 도구

## 라이선스

MIT. [`LICENSE`](LICENSE)를 참조하세요.
