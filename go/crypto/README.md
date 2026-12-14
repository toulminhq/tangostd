# crypto

AES-256-GCM 대칭 암·복호화와 TOTP 기반 OTP 생성·검증 패키지 (ssac `pkg/crypto`에서 옮김).

## 개요

민감 데이터 저장 시 쓸 AES-256-GCM 암호화와, 2단계 인증(2FA)용 TOTP(RFC 6238) 시크릿 발급·코드 검증을 제공한다. 암호화 키는 32바이트 hex 문자열(64자)로 받고, 암호문은 base64로 인코딩된 `nonce || sealed` 구조로 주고받는다. OTP는 `otpauth://` URL을 함께 내므로 QR 코드 렌더링에 바로 쓸 수 있다.

함수는 toulmin rule/do 꼴이다. 입력은 이름 붙은 in으로 받고, 출력은 호출 자리가 선언한 out으로 쓴다(`backing.Set`). TANGO 문서에서 부를 수 있는 함수 목록은 `Funcs`(toulmin.Registry)다.

| 함수 | 꼴 | in | out |
|---|---|---|---|
| `Encrypt` | do | `plaintext: string`, `key: string` | `ciphertext: string` |
| `Decrypt` | do | `ciphertext: string`, `key: string` | `plaintext: string` |
| `GenerateOTP` | do | `issuer: string`, `account-name: string` | `secret: string`, `url: string` |
| `VerifyOTP` | rule | `code: string`, `secret: string` | — |
| `HashToken` | do | `token: string` | `hash: string` (SHA-256 hex 64자 — 토큰은 이 해시로만 저장·조회) |

모두 `func(ctx toulmin.Context, backing toulmin.Backing) error`(do) 또는 `func(ctx toulmin.Context, backing toulmin.Backing) (float64, any)`(rule)이다. 빠지거나 타입이 틀린 입력은 do에선 error, rule에선 -1 + 근거(error)다.

## 공개 API

### Encrypt (do)

평문을 AES-256-GCM으로 암호화한다. GCM nonce는 매 호출마다 `crypto/rand`로 새로 만들어 암호문 앞에 붙인 뒤 전체를 base64로 인코딩한다.

- in `plaintext` — 평문
- in `key` — 32바이트 키 (hex, 64자)
- out `ciphertext` — base64(`nonce || sealed`)

에러: 키 hex 디코딩 실패, 키 길이 불일치(AES 키 크기가 아님), nonce 생성 실패.

### Decrypt (do)

`Encrypt`가 만든 `base64(nonce || sealed)` 암호문을 복호화한다.

- in `ciphertext` — base64 암호문
- in `key` — 32바이트 키 (hex)
- out `plaintext` — 복호화된 평문

에러: base64/hex 디코딩 실패, 키 길이 불일치, 암호문이 nonce보다 짧음(`ciphertext too short`), GCM 인증 태그 불일치(위변조·다른 키).

### GenerateOTP (do)

`issuer`·`account-name`으로 TOTP 시크릿과 프로비저닝 URL을 만든다.

- in `issuer` — 서비스 이름 (예: `"ACME"`)
- in `account-name` — 사용자 식별자 (예: 이메일)
- out `secret` — base32 TOTP 시크릿
- out `url` — `otpauth://totp/...` URL (QR 코드용)

에러: `totp.Generate` 실패(예: 빈 issuer·account-name) 시 그 에러.

### VerifyOTP (rule)

6자리 TOTP 코드가 시크릿과 지금 맞는지 판정한다.

- in `code` — 사용자 입력 코드
- in `secret` — 저장된 base32 시크릿

판정: 맞으면 `+1, nil`. 틀리면 `-1, error("invalid OTP code")`. 입력 오류도 `-1`이고 근거는 그 입력 오류다.

## 사용 예시

Go에서 직접 부를 때(생성 코드도 같은 꼴):

```go
key := "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef" // 32바이트 hex
ctx := toulmin.NewContext()

err := crypto.Encrypt(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "plaintext", Value: "hello"},
    toulmin.InSpec{Name: "key", Value: key},
    toulmin.OutSpec{Name: "ciphertext", Path: []string{"cipher"}},
})

err = crypto.Decrypt(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "ciphertext", Path: []string{"cipher"}},
    toulmin.InSpec{Name: "key", Value: key},
    toulmin.OutSpec{Name: "plaintext", Path: []string{"plain"}},
})
// ctx.Get("plain") == "hello"

err = crypto.GenerateOTP(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "issuer", Value: "ACME"},
    toulmin.InSpec{Name: "account-name", Value: "user@example.com"},
    toulmin.OutSpec{Name: "secret", Path: []string{"otp-secret"}},
    toulmin.OutSpec{Name: "url", Path: []string{"otp-url"}},
})

verdict, evidence := crypto.VerifyOTP(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "code", Value: "123456"},
    toulmin.InSpec{Name: "secret", Path: []string{"otp-secret"}},
})
// verdict == 1 → 일치, -1 → 불일치(evidence = "invalid OTP code")
```

## 외부 의존성

- `crypto/aes`, `crypto/cipher`, `crypto/rand` (표준 라이브러리) — AES-256-GCM
- `encoding/base64`, `encoding/hex` — 키·암호문 인코딩
- `github.com/pquerna/otp/totp` — TOTP 시크릿 생성과 코드 검증
