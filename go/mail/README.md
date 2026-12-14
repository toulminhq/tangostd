# mail

SMTP 기반 이메일 발송 do 패키지.

## 개요

TANGO 업무가 do로 부르는 `SendEmail`(plain text)과 `SendTemplateEmail`(HTML 템플릿), 계정 메일 `SendAccountMail`·`SendSecurityNotice`를
제공한다. Go 표준 `net/smtp`로 PLAIN 인증 후 보낸다. `net/smtp`는 `context.Context`를
받지 않으므로 Go context는 쓰지 않는다. 출력은 없고, 실패하면 error를 돌려주어 업무가 멈춘다.
`Funcs`(funcs.go)가 네 함수를 등록한다. 계정 메일 두 함수는 실패를 오류로 돌려주지 않는다(아래).

## TANGO do

꼴은 모두 `func(ctx toulmin.Context, backing toulmin.Backing) error`.

### `SendEmail`

| in | 타입 | 설명 |
|---|---|---|
| host | string | SMTP 호스트 (예: `smtp.gmail.com`) |
| port | int64 | SMTP 포트 (예: 587) |
| username | string | 인증 사용자명 (선택, 없으면 `""`) |
| password | string | 인증 비밀번호 (선택, 없으면 `""`) |
| from | string | 발신자 주소 |
| to | string | 수신자 주소 |
| subject | string | 제목 |
| body | string | 본문 (plain text) |

### `SendTemplateEmail`

| in | 타입 | 설명 |
|---|---|---|
| to | string | 수신자 주소 |
| subject | string | 제목 |
| template-name | string | `html/template` 소스 문자열 |
| data | any | 템플릿에 넘길 데이터(선택, 템플릿 안에서 `.`). 없으면 nil로 실행한다 |

SMTP 설정은 환경변수 `SMTP_HOST`, `SMTP_PORT`, `SMTP_USERNAME`, `SMTP_PASSWORD`,
`SMTP_FROM`에서 읽는다. 템플릿 파싱/실행 실패도 error다.

### `SendAccountMail`

계정 토큰 메일(비밀번호 재설정·이메일 인증·이메일 변경 확인 링크). nisabit `notify.SendAccountMail`을 옮겼다.
위 두 do와 달리 **발송 실패를 오류로 돌려주지 않는다** — 응답으로 이메일 존재 여부·발송 성패가 드러나지 않게 실패는 서버 로그(`slog`)로만 남기고 `accepted`는 늘 `true`다.

| in | 타입 | 설명 |
|---|---|---|
| to | string | 수신자 (선택). 비면 보내지 않는다(가입되지 않은 주소 — 응답은 같다) |
| token | string | 평문 토큰 (선택). 비면 보내지 않는다. 로그에 남기지 않는다 |
| subject | string | 제목 (UTF-8 MIME B 인코딩) |
| link-path | string | 링크의 웹 경로 (예: `/reset-password`) |
| body | string | `text/template` 소스. `.link` = APP_BASE_URL + link-path + `?token=` + 쿼리 이스케이프한 토큰, `.token` = 토큰 |
| purpose | string | 로그 이름 (선택) |
| default-from | string | `MAIL_FROM`이 없을 때 발신자 (선택) |
| default-base-url | string | `APP_BASE_URL`이 없을 때 웹 주소 (선택) |

| out | 타입 | 설명 |
|---|---|---|
| accepted | bool | 늘 `true` |

### `SendSecurityNotice`

토큰이 없는 계정 보안 알림 메일(예: 이메일이 바뀌었음을 옛 주소로). nisabit `notify.SendSecurityNotice`를 옮겼다. 발송 실패는 `SendAccountMail`처럼 로그로만 남는다. 출력은 없다.

| in | 타입 | 설명 |
|---|---|---|
| to | string | 수신자 (선택). 비면 보내지 않는다 |
| subject | string | 제목 |
| body | string | `text/template` 소스. `.base` = APP_BASE_URL, `.detail` = detail |
| detail | string | 본문에 넣을 값 (선택) |
| kind | string | 로그 이름 (선택) |
| default-from | string | `MAIL_FROM`이 없을 때 발신자 (선택) |
| default-base-url | string | `APP_BASE_URL`이 없을 때 웹 주소 (선택) |

두 함수의 SMTP 설정은 환경변수 `SMTP_HOST`(비면 발송 끔 — 개발 기본), `SMTP_PORT`(기본 587),
`SMTP_USERNAME`, `SMTP_PASSWORD`, `MAIL_FROM`, `APP_BASE_URL`에서 읽는다(`SendTemplateEmail`의 `SMTP_FROM`이 아니라 `MAIL_FROM`).
필수 입력 누락·입력 타입 오류·템플릿 오류만 error다.

## 사용 예시

```go
ctx := toulmin.NewContext()
err := mail.SendEmail(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "host", Value: "smtp.gmail.com"},
    toulmin.InSpec{Name: "port", Value: int64(587)},
    toulmin.InSpec{Name: "username", Value: "user@example.com"},
    toulmin.InSpec{Name: "password", Value: os.Getenv("SMTP_PASSWORD")},
    toulmin.InSpec{Name: "from", Value: "noreply@example.com"},
    toulmin.InSpec{Name: "to", Path: []string{"user", "email"}},
    toulmin.InSpec{Name: "subject", Value: "Hello"},
    toulmin.InSpec{Name: "body", Value: "plain text body"},
})

err = mail.SendTemplateEmail(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "to", Value: "recipient@example.com"},
    toulmin.InSpec{Name: "subject", Value: "HTML Mail"},
    toulmin.InSpec{Name: "template-name", Value: "<h1>Hello {{.name}}</h1>"},
    toulmin.InSpec{Name: "data", Value: map[string]any{"name": "Kim"}},
})
```
