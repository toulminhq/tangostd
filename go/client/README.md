# client

요청한 클라이언트(IP·User-Agent)를 세션·보안 활동 기록용으로 묘사한다. nisabit `mail.ClientInfo`의 파싱 부분을 옮겼다. gin에서 IP·UA를 꺼내는 일은 하지 않는다 — 호스트(yongol)가 `맥락["client"]` 예약 루트에 넣고, 업무가 그 값을 입력으로 넘긴다. 위치(GeoIP)는 조회하지 않는다.

## 함수 (`Funcs`)

| 함수 | 꼴 | in | out |
|---|---|---|---|
| `Describe` | do | `ip: string` (선택), `user-agent: string` (선택) | `info: map[string]any` |

`info`의 키:

| 키 | 값 |
|---|---|
| `ip` | 최대 45바이트 |
| `user-agent` | 앞뒤 공백 제거, 최대 512바이트(UTF-8 경계에서 자름) |
| `browser` | `Chrome`, `Edge`, `Firefox`, `Safari`, `Opera`, `Samsung Internet`, `curl`, `Hurl`, 모르면 `""` |
| `os` | `Windows`, `macOS`, `iOS`, `Android`, `ChromeOS`, `Linux`, 모르면 `""` |
| `device-type` | `desktop`, `mobile`, `tablet`, 모르면 `""` |

흔한 브라우저·OS만 알아본다(정확한 기기 식별이 아니라 사용자가 자기 기기를 알아보는 데 쓴다).

```markdown
3. `C` 면 {ip: 맥락["client"]["ip"], user-agent: 맥락["client"]["user-agent"]} 로 `client`.`Describe` 해서 맥락["device"] 에 info 를 쓴다
```
