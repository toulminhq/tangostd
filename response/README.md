# response

TANGO 업무가 만드는 HTTP 응답. do 함수들이 예약 맥락 키 `"response"`에 `response.Value` 하나를 쌓고, 호스트(yongol 다리)가 업무 실행 뒤 `response.From(ctx)`로 꺼내 응답한다. 레거시 yongol `@response { user: user }`는 `{user: 맥락["user"]} 로 `response`.`JSON` 한다`와 1:1이다.

## 값 (`Value`)

```go
type Value struct {
	Kind     Kind           // "json" | "no-content" | "redirect" | "file" | "" (종류 do 를 안 부름)
	Status   int            // 0 = op의 OpenAPI 성공 응답 상태
	Body     map[string]any // KindJSON
	Location string         // KindRedirect
	File     FileData       // KindFile
	Headers  http.Header    // Header — 종류와 무관하게 누적
	Cookies  []*http.Cookie // Cookie·ClearCookie — 종류와 무관하게 누적
}

type FileData struct {
	Path        string // 호스트가 보낼 로컬 파일 (Content 와 둘 중 하나)
	Content     []byte // 파일 내용 (file.Download 의 body 등)
	Filename    string // 기본: Path 의 base
	ContentType string // 기본: Filename 확장자로, 모르면 application/octet-stream
	Disposition string // "attachment"(기본) | "inline"
}
```

- `From(ctx toulmin.Context) (Value, bool)` — 꺼내기. 응답 do를 하나도 안 불렀으면 `false`.
- **종류 do**(`JSON`, `JSONStatus`, `NoContent`, `Redirect`, `File`)는 `Kind`를 정하고 `Status`·`Body`·`Location`·`File`을 새로 채운다(마지막에 부른 것이 이긴다). `Headers`·`Cookies`는 그대로 둔다.
- **덧붙는 do**(`Header`, `Cookie`, `ClearCookie`)는 `Headers`·`Cookies`에 더하기만 한다. 종류 do 앞에서 부르든 뒤에서 부르든 남는다.
- 모든 do는 업무를 멈추지 않는다(성공이면 `nil`). 입력이 틀리면 error로 업무가 멈춘다. 거절(4xx)은 `errors.Response`가 맡는다.
- 다리: `Headers`를 쓰고, `Cookies`마다 `http.SetCookie`(gin은 `c.Writer`), 그리고 `Kind`에 따라 — `json`: `Status`(0이면 OpenAPI 성공 상태)로 `Body`, `no-content`: 204, `redirect`: `Location` 헤더와 `Status`, `file`: `Content-Type`과 `Content-Disposition: mime.FormatMediaType(Disposition, {"filename": Filename})`을 두고 `Path` 파일 또는 `Content`. `Kind`가 빈 값이면 다리가 정한다.

## 함수 (`Funcs`)

| 함수 | 꼴 | in | 하는 일 |
|---|---|---|---|
| `JSON` | do | `"*": any` (와일드카드) | 인자 객체 전체가 본문. 상태 0 |
| `JSONStatus` | do | `status: int64` (필수, 100–599), `body: map[string]any` (없으면 `{}`) | 상태를 정한 JSON (성공 응답이 둘 이상인 op) |
| `NoContent` | do | — | 204 |
| `Redirect` | do | `location: string` (필수), `status: int64` (301·302·303·307·308, 기본 302) | 리다이렉트 |
| `File` | do | `path`·`content` 중 하나, `filename`, `content-type`, `disposition` (모두 `string`) | 파일 내려받기·바로 보기. `path`에 `..` 요소가 있으면 오류 |
| `Cookie` | do | `name` (필수), `value`, `max-age: int64`, `path`, `domain`, `secure: bool`, `http-only: bool`, `same-site` | Set-Cookie 더하기 |
| `ClearCookie` | do | `name` (필수), `path`, `domain` | 쿠키 지우기 (Max-Age=0) |
| `Header` | do | `name`, `value` (필수) | 응답 헤더 더하기 (`Add`) |

- `JSON`: 인자 이름이 그대로 응답 필드 이름이다. 이름은 op마다 다르므로 Usage `in:`이 와일드카드이고 tango은 인자 이름을 대조하지 않는다. 맥락에 없는 참조는 `nil`(JSON `null`), 출력 블록은 무시한다.
- `JSONStatus`: 상태가 본문 밖 입력이므로 본문 필드 이름을 예약하지 않는다.
- `Cookie` 기본값은 tangostd `auth` 세션 쿠키와 같다: `Path=/`, `Secure`, `HttpOnly`, `SameSite=Lax`, Domain 없음(host-only). `max-age` 0·없음은 세션 쿠키, 음수는 삭제. `same-site`는 `lax`·`strict`·`none`(대소문자 무시)이고 `none`은 `secure`가 필요하다. TANGO에는 불·음수 리터럴이 없으므로 `secure`·`http-only`를 끄려면 맥락의 bool을 넘기고, 지우기는 `ClearCookie`를 쓴다.
- `ClearCookie`: 브라우저는 이름·path·domain으로 쿠키를 찾으므로 설정할 때와 같은 `path`·`domain`을 준다.

```markdown
1. {key: 맥락["doc"]["key"]} 로 `file`.`Download` 해서 {body: 맥락["data"]} 에 쓴다
2. {content: 맥락["data"], filename: 맥락["doc"]["name"], disposition: "inline"} 로 `response`.`File` 한다
3. {name: "sid", value: 맥락["sess"]["token"], max-age: 86400} 로 `response`.`Cookie` 한다
4. {status: 202, body: {job: 맥락["job"]["id"]}} 로 `response`.`JSONStatus` 한다
5. {location: 맥락["next"], status: 303} 로 `response`.`Redirect` 한다
6. {name: "Cache-Control", value: "no-store"} 로 `response`.`Header` 한다
```
