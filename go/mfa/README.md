# mfa

인증 앱(TOTP) 2단계 인증과 백업 코드 do 패키지. nisabit `internal/mfa`(`NewTotpSecret`, `CheckTotp`, `GenerateBackupCodes`, `HashBackupCode`)를 rule/do 꼴로 옮겼다. 암호·검증 동작은 원본과 같다.

`crypto`의 `GenerateOTP`·`VerifyOTP`와 다른 점: TOTP 비밀을 평문이 아니라 **사용자에 묶인 AES-256-GCM 암호문**으로 저장하게 하고, 통과한 **시간 칸(step)** 을 내어 같은 칸의 코드를 다시 받지 않게(재사용 방지) 한다. 백업 코드도 사용자에 묶인 HMAC으로만 저장한다.

## 키

- 모든 함수가 `key-env`(마스터 키를 담은 **환경 변수의 이름**)와 `domain`(키 분리 이름, 예: 앱 이름)을 받는다. 키 값은 TANGO 문서·코드에 두지 않는다.
- 마스터 키는 64자리 hex(32바이트)이고 부를 때마다 읽는다. 없거나 형식이 틀리면 오류(fail closed).
- 하위 키 = HMAC-SHA256(마스터 키, `"<domain> mfa <용도>"`). 용도는 `totp-secret v1`(비밀 암호화)과 `backup-code v1`(백업 코드 해시).
- 비밀 암호문 = `"v1:"` + base64(nonce 12바이트 ‖ 암호문+태그), AAD = `"<domain>-totp-secret:<user-id>"` — 다른 사용자 행으로 옮긴 암호문은 풀리지 않는다.

## 함수 (`Funcs`)

모두 do(`func(ctx toulmin.Context, backing toulmin.Backing) error`)이고, 아래 in 외에 `key-env: string`, `domain: string`을 받는다.

| 함수 | in | out |
|---|---|---|
| `NewTotpSecret` | `user-id: int64`(> 0), `account-name: string`, `issuer: string` | `secret: string`(base32, 패딩 없음 — 한 번만 보여 준다), `secret-enc: string`(저장할 암호문), `otpauth-uri: string` |
| `CheckTotp` | `user-id: int64`, `secret-enc: string`, `code: string`, `last-used-step: int64` | `failed: bool`, `step: int64` |
| `GenerateBackupCodes` | `user-id: int64` | `codes: []string`(`xxxxx-xxxxx` 10개, 한 번만 보여 준다), `hashes: []string`(저장할 해시, 같은 순서) |
| `HashBackupCode` | `user-id: int64`, `code: string` | `hash: string` |

- `NewTotpSecret`: 160비트 난수 비밀. `otpauth://totp/<issuer>:<account-name>?secret=…&issuer=…&algorithm=SHA1&digits=6&period=30`.
- `CheckTotp`: RFC 6238(SHA-1, 6자리, 30초), 현재 칸의 앞뒤 한 칸까지 받는다. `last-used-step` 이하의 칸은 건너뛴다. 공백은 무시하고, 6자리 숫자가 아니거나 맞는 칸이 없으면 `failed=true, step=0`. 맞으면 `failed=false`와 그 칸 — 호출하는 쪽이 저장소에서 원자적으로 차지한다. 비밀을 풀지 못하면(키 없음·틀림, 암호문 손상, 다른 사용자) 틀린 코드가 아니라 오류다.
- `GenerateBackupCodes`: 소문자 base32 10자(50비트) 코드 10개, 서로 다르다.
- `HashBackupCode`: 대소문자·하이픈·공백·탭을 무시하고 HMAC-SHA256(`"<user-id>:<코드>"`) hex. `GenerateBackupCodes`가 낸 해시와 같으므로 이 값으로 찾는다.

## 사용 예시

```markdown
1. {user-id: 맥락["users"]["id"], secret-enc: 맥락["secret"]["secret-enc"], code: 맥락["request"]["code"], last-used-step: 맥락["secret"]["last-used-step"], key-env: "MFA_ENCRYPTION_KEY", domain: "myapp"} 로 `mfa`.`CheckTotp` 해서 {failed: 맥락["chk"]["failed"], step: 맥락["chk"]["step"]} 에 쓴다
```

## 외부 의존성

표준 라이브러리만 쓴다(`crypto/aes`, `crypto/cipher`, `crypto/hmac`, `crypto/sha1`, `crypto/sha256`, `crypto/rand`, `encoding/base32`, `encoding/base64`, `encoding/hex`).
