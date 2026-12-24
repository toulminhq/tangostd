//ff:func feature=text type=util control=sequence
//ff:what GenerateSlug — do: 텍스트를 URL-safe slug로 바꿔 slug로 쓴다
package text

import (
	"github.com/gosimple/slug"
	"github.com/tangine/tangine/go/pkg/tangine"
)

// @func generateSlug
// @description 텍스트를 URL-safe slug로 변환한다
//
// GenerateSlug reads text and writes slug (lower case, hyphen separated,
// transliterated by gosimple/slug).
func GenerateSlug(ctx tangine.Context, backing tangine.Backing) error {
	text, err := tangine.Arg[string](ctx, backing, "text")
	if err != nil {
		return err
	}
	return backing.Set(ctx, "slug", slug.Make(text))
}
