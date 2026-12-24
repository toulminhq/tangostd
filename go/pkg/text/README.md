# text

텍스트 변환·가공 함수 (slug 생성, HTML 새니타이즈, 유니코드 안전 truncate). ssac `pkg/text`에서 옮김.

## 개요

세 함수를 tangine do 꼴(`func(ctx tangine.Context, backing tangine.Backing) error`)로 제공한다: URL-safe slug 변환(`GenerateSlug`), XSS 방지 HTML 새니타이즈(`SanitizeHTML`), 유니코드 안전 말줄임(`TruncateText`). 입력은 이름 붙은 in으로 받고, 출력은 호출 자리가 선언한 out으로 쓴다(`backing.Set`). TANGDOWN 문서에서 부를 수 있는 함수 목록은 `Funcs`(tangine.Registry)다. 외부 라이브러리는 `github.com/gosimple/slug`와 `github.com/microcosm-cc/bluemonday`(UGC 정책)이다.

| 함수 | 꼴 | in | out |
|---|---|---|---|
| `GenerateSlug` | do | `text: string` | `slug: string` |
| `SanitizeHTML` | do | `html: string` | `sanitized: string` |
| `TruncateText` | do | `text: string`, `max-length: int64`, `suffix: string`(선택) | `truncated: string` |

빠지거나 타입이 틀린 입력은 error다.

## 공개 API

### GenerateSlug (do)

텍스트를 URL-safe slug(소문자 + 하이픈)로 바꾼다. `gosimple/slug`로 다국어 transliteration을 지원한다.

- in `text` — 원본 텍스트
- out `slug` — 변환된 slug

### SanitizeHTML (do)

`bluemonday.UGCPolicy()`로 HTML에서 스크립트, 이벤트 핸들러, 위험 속성을 지운다. 댓글·게시글 본문 같은 사용자 입력 HTML을 저장하기 전에 부른다.

- in `html` — 원본 HTML
- out `sanitized` — 새니타이즈된 HTML

### TruncateText (do)

`[]rune` 단위로 잘라 깨진 문자가 나오지 않는다. 원본이 `max-length` rune 이하면 그대로 쓴다. `suffix`가 없거나 빈 문자열이면 `"..."`를 쓴다.

- in `text` — 원본 텍스트
- in `max-length` — 최대 rune 개수 (int64, 음수면 error)
- in `suffix` — 말줄임 접미사 (선택, 기본 `"..."`)
- out `truncated` — 자른 결과

## 사용 예시

```go
import (
    "github.com/tangine/tangstd/go/pkg/text"
    "github.com/tangine/tangine/go/pkg/tangine"
)

ctx := tangine.NewContext()

_ = text.GenerateSlug(ctx, tangine.Backing{
    tangine.InSpec{Name: "text", Value: "Hello World"},
    tangine.OutSpec{Name: "slug", Path: []string{"slug"}},
})
// ctx.Get("slug") == "hello-world"

_ = text.SanitizeHTML(ctx, tangine.Backing{
    tangine.InSpec{Name: "html", Value: `<p onclick="x()">hi</p><script>evil()</script>`},
    tangine.OutSpec{Name: "sanitized", Path: []string{"clean"}},
})
// ctx.Get("clean") == "<p>hi</p>"

_ = text.TruncateText(ctx, tangine.Backing{
    tangine.InSpec{Name: "text", Value: "긴 문장입니다"},
    tangine.InSpec{Name: "max-length", Value: int64(3)},
    tangine.OutSpec{Name: "truncated", Path: []string{"summary"}},
})
// ctx.Get("summary") == "긴 문..."
```
