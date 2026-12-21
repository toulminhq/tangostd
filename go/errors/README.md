# errors

일반 DoFunc은 HTTP 상태를 결정하지 않는다(TSV-021). 조회 결과의 부재는 `session.Get`처럼 `found`로 전달한다. 기술적 오류는 그대로 전파하거나 `Status`를 생략한 `ServiceError`로 감싼다. HTTP·CLI Controller가 각 전송 방식에 맞게 변환한다.

`Cause`는 내부 원인이다. 외부에 표시할 수 있는 내용만 `Message`와 `Details`에 넣는다. `New`와 `Wrap`은 HTTP 상태를 지정하므로 일반 DoFunc에서 호출하지 않는다.

## 공개 API

### 타입

- `ServiceError struct{ Status int; Code string; Message string; Details map[string]any; Cause error }` — 서비스 에러 canonical 타입. OpenAPI `ErrorResponse`(error/code/details)로 매핑된다.
- `(e *ServiceError) Error() string` — `Message`를 그대로 반환. 불투명하게 다루는 호출자도 문자열을 얻는다.
- `(e *ServiceError) Unwrap() error` — `Cause`를 노출해 `errors.Is` / `errors.As`가 체인을 추적할 수 있게 한다.

### 생성자

- `New(status int, code, message string) *ServiceError` — 원인 없이 새 에러 생성. (예: 검증 실패, 잔액 부족 등 의도된 비즈니스 에러)
- `Wrap(status int, code, message string, cause error) *ServiceError` — 하위 에러(`sql.ErrNoRows`, `bcrypt` mismatch 등)를 감싸 서비스 에러로 변환. `cause`는 서버 로그용으로 보존된다.
- `WithDetails(err *ServiceError, details map[string]any) *ServiceError` — 필드별 검증 오류 등 구조화된 부가정보 부착. `nil` 수신자는 안전하게 `nil` 반환.

### TANGDOWN do

- `Response(ctx tangine.Context, backing tangine.Backing) error` — 업무를 멈추는 거절 do. in: `code: int64`, `message: string`. 늘 `*ServiceError{Status: code, Message: message}`(Code는 비움)를 돌려주므로 호출자는 `errors.As`로 꺼내 `Status`를 HTTP 상태로, `Message`를 본문으로 쓴다. 입력이 없거나 타입이 틀리면 `*ServiceError`가 아닌 일반 error다.
- `Funcs` — `tangine.Registry{"Response": …}`.

```markdown
2. `응시 가능` 이 아니면 {code: 403, message: "exam_close"} 로 `error`.`Response` 한다
```
