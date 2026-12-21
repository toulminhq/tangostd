# tangostd (C)

Go `tangostd`를 C로 이식한 0.10.0 버전입니다. toulmin/c 엔진(`../../toulmin/c`)에서 동작합니다.
등록명, Usage, kebab-case 입출력 이름이 Go와 같아 같은 TANGO 문서로 실행할 수 있습니다.

## 설치

C11 컴파일러, make, OpenSSL libcrypto, libxcrypt(`libcrypt`)가 필요합니다.
기본 toulmin/c 경로는 `../../toulmin/c`입니다. 다른 위치라면 `TOULMIN=<path>`를 지정합니다.

```sh
make            # libtangostd.a (also builds toulmin/c's libtoulmin.a)
make test       # one test program per package, build/test_<pkg>
make install PREFIX=/usr/local   # installs headers, libtangostd.a and tangostd.pc
```

toulmin/c를 먼저 설치합니다(`make -C ../../toulmin/c install`). 이후 pkg-config로 플래그를 확인합니다.

```sh
cc app.c $(pkg-config --cflags --libs tangostd)
```

## 사용법

패키지마다 `include/tangostd/<pkg>.h` 헤더가 있습니다. 규칙과 동작의 함수명은 `tangostd_<pkg>_<snake_case name>`이고 레지스트리는 `tangostd_<pkg>_funcs`입니다.

```c
#include <tangostd/auth.h>

toulmin_context *ctx = toulmin_map_context_create();
toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
const char *out_path[] = {"hash"};
toulmin_spec *specs[] = {
    toulmin_in_spec_value("password", toulmin_value_string("s3cret")),
    toulmin_out_spec("hashed-password", out_path, 1),
};
toulmin_error *err = tangostd_auth_hash_password(ctx, specs, 2, NULL);
/* on success, ctx->get(ctx, "hash") holds the bcrypt hash (borrowed) */
```

메모리 소유권은 toulmin/c를 따릅니다.
- **값**은 참조 횟수를 셉니다. 헤더의 “steals”는 함수가 호출자의 참조를 넘겨받는다는 뜻입니다.
- **오류**는 호출자가 `toulmin_error_free`로 해제합니다.
- **결과와 상태 기계 객체**는 각 패키지의 `_free` 또는 `_clear`로 해제합니다.
- **근거**를 그래프가 보관하면 `toulmin_graph_set_evidence_destructor(g, toulmin_value_release)`를 설정합니다.

## 라이브러리

| 라이브러리 | 사용 패키지 | 용도 |
|---|---|---|
| OpenSSL libcrypto | auth, crypto, mfa | 널리 쓰이는 라이브러리로 HMAC-SHA1/SHA256, SHA-256, AES-GCM, 안전한 난수와 상수 시간 비교에 사용합니다. |
| libxcrypt (`-lcrypt`) | auth | bcrypt(`$2a$`/`$2b$`)를 지원하는 glibc 표준 crypt 구현으로 Go의 `golang.org/x/crypto/bcrypt`에 대응합니다. |

JWT, TOTP, base32, base64, JSON과 URL 이스케이프는 Go의 출력과 오류 메시지에 맞춰 내부에서 구현합니다.

## Go와의 차이

C의 관례를 따르며 다음 차이를 별도 추상화 계층으로 감추지 않습니다.

- **값**
  - Go `any`는 `toulmin_value`입니다. 구조체·인터페이스는 Go `%T` 형식의 타입 태그(예: `"*approve.Budget"`)를 지닌 PTR 값입니다.
  - 타입이 있는 nil은 없습니다. nil 맵·슬라이스는 일반 nil 또는 빈 값입니다.
  - 맥락 경로는 맵만 탐색하므로 경로로 접근하는 moderate의 작성자나 채널 같은 구조체도 맵으로 저장합니다.
- **숫자** — `int`와 `int64`는 `int64_t`입니다. 시각은 유닉스 기준 나노초이며 기간도 나노초입니다.
- **오류** — `errors.As`에 해당하는 `toulmin_error_as`와 지정된 오류 비교 모두 타입 태그를 씁니다.
  - 할당과 OpenSSL 등 C에서만 발생하는 오류에만 새 메시지를 둡니다.
- **패닉** — `config.MustGet`은 stderr에 기록하고 복구 불가능한 `abort()`를 호출합니다. Go가 nil 입력으로 패닉을 일으키는 경우 빈 값으로 처리하거나 오류를 반환합니다.
- **옵션과 클로저** — Go 함수형 옵션은 설정 구조체(queue `PublishTx`)로, 인터페이스는 함수 포인터와 `self`가 있는 구조체로 옮깁니다(cache, session, file, queue 백엔드, moderate Classifier, google HTTP 클라이언트).
- **문자열**
  - 대부분 C 문자열로 읽으므로 중간에 있는 NUL 이후의 바이트가 사라집니다.
  - 일부 패키지(mfa, google)는 ASCII 공백과 대소문자만 처리합니다.
  - expression과 redact는 glibc C.UTF-8 로캘로 유니코드 대소문자를 처리합니다.
- **포인터** — expression에서는 주소 대신 타입 태그를 비교합니다.
- **file:**
  - Go `os.Root` 대신 Linux `openat2(RESOLVE_BENEATH)`를 사용해 Linux에서만 동작합니다.
  - Upload와 Download는 바이트 버퍼를 사용합니다.
  - 오류 메시지는 C 형식(`op path: strerror`)입니다.
- **google** — 기본 HTTP 클라이언트가 없습니다. `tangostd_google_init` 호출이 없으면 “no HTTP client” 오류가 발생합니다.
- **JSON** — 값 뒤에 데이터가 있으면 오류입니다. 숫자는 int64 또는 double입니다.
- **페이지 처리** — C에는 제네릭이 없어 `Page`와 `Cursor` 항목을 `toulmin_value` 목록으로 표현합니다.
- **redact** — `ReplaceAttr`은 (key, value) 쌍을 받는 함수입니다.

## C 어댑터

- `expression.Each`는 `toulmin.FuncEntry` 태그가 달린 `toulmin_func_entry` 포인터를 받아 항목별 독립 맥락에서 동작을 실행합니다. `MatchesPattern`은 POSIX 확장 정규식을 사용하며 Go 문법과 차이가 있습니다.
- `authz.Check`는 user_data에 신뢰하는 호스트 규칙의 `toulmin_func_entry *`를 빌려 씁니다. action, resource, 선택 항목 resource-id와 owners를 검증하고 원래 맥락과 specs, NULL 사용자 데이터로 규칙을 호출합니다. 오류 근거 없이 정확히 +1이어야 허용합니다. 근거는 소유권을 넘긴 `toulmin_value *` 또는 NULL이어야 합니다. 누락되거나 잘못된 정책은 거부합니다. 개발용 `DISABLE_AUTHZ=1`은 검증과 정책을 건너뜁니다. 생성한 C에서는 신뢰하는 호스트가 `ctx->set(ctx, "tangostd/authz", toulmin_value_ptr("tangostd/authz", &policy, NULL))`로 등록합니다. 맥락이 유지되는 동안 항목의 수명을 보장하고 호스트가 연결을 관리하세요.
- `storage`와 `mail`은 user_data로 `tangostd_storage_transport` 또는 `tangostd_mail_transport`를 받습니다. S3 요청과 서명, SMTP는 호스트가 처리합니다. 메일 템플릿은 점과 필드 치환을 지원합니다. 계정·보안 알림은 Go와 같은 최선형 전송 정책을 따릅니다.
- `image`는 PNG, GIF, JPEG 입력에 `libgd.so.3`을 사용합니다. 디코딩 전에 크기를 제한하고 GD 리샘플링으로 중앙을 자릅니다. Go Lanczos와 픽셀이 다를 수 있습니다.
- `text.GenerateSlug`는 iconv로 음역합니다. `SanitizeHTML`은 일부 서식만 보존하고 속성을 제거합니다.
- 업무 예제는 [tangobiz/tango](../../tangobiz/tango/bizdemo)에 있습니다. C 레지스트리는 개별 규칙과 할인 연산을 제공합니다. 적용된 할인은 DiscountSpec 포인터를 빌려 씁니다.

## 레지스트리 밖의 Go 도구

| 패키지 | 이식하지 않은 항목 | 이유 |
|---|---|---|
| authz | Init, Ownerships, OwnershipMapping | 호스트가 권한 규칙 제공 |
| pgtypex | 패키지 전체 | pgx/oapi 타입 변환 |
| policy | Guard, GuardDebug, ContextFunc, RequestContext | net/http |
| feature | ActiveFeatures, Inject, Require, ContextFunc | net/http |
| moderate | Guard, ExtractFunc | net/http |
| auth | 쿠키 도구(CookieAttrs, Set/ClearAuthCookies, Extract*FromCookie) | net/http |
| file | NewS3File과 S3 메서드 | AWS SDK |
| queue | Start/Starter, traceparent 전파 | Go 맥락 취소와 고루틴, otel |
| mfa | 독립 함수 newGCM | C에는 AEAD 객체가 없어 암호화 내부의 정적 함수로 구현 |
