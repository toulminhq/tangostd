//ff:func feature=text type=util control=sequence
//ff:what SanitizeHTML — do: HTML에서 위험한 태그·속성을 지워(XSS 방지) sanitized로 쓴다
package text

import (
	"github.com/microcosm-cc/bluemonday"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func sanitizeHTML
// @description HTML에서 위험한 태그와 속성을 제거한다 (XSS 방지)
//
// SanitizeHTML reads html and writes sanitized, the result of
// bluemonday.UGCPolicy (scripts, event handlers and unsafe attributes gone).
func SanitizeHTML(ctx toulmin.Context, backing toulmin.Backing) error {
	html, err := toulmin.Arg[string](ctx, backing, "html")
	if err != nil {
		return err
	}
	return backing.Set(ctx, "sanitized", bluemonday.UGCPolicy().Sanitize(html))
}
