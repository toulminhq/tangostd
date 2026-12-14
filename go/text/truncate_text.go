//ff:func feature=text type=util control=sequence
//ff:what TruncateText — do: 텍스트를 rune 단위로 max-length까지 잘라 truncated로 쓴다
package text

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func truncateText
// @description 유니코드 안전하게 텍스트를 자른다
//
// TruncateText reads text, max-length (runes) and the optional suffix
// (default "...") and writes truncated. Text of at most max-length runes is
// written unchanged; longer text is cut to max-length runes and suffix is
// appended. A negative max-length is an error.
func TruncateText(ctx toulmin.Context, backing toulmin.Backing) error {
	text, err := toulmin.Arg[string](ctx, backing, "text")
	if err != nil {
		return err
	}
	maxLength, err := toulmin.Arg[int64](ctx, backing, "max-length")
	if err != nil {
		return err
	}
	if maxLength < 0 {
		return fmt.Errorf("text: max-length must not be negative, got %d", maxLength)
	}
	suffix, err := toulmin.OptArg[string](ctx, backing, "suffix")
	if err != nil {
		return err
	}
	if suffix == "" {
		suffix = "..."
	}
	runes := []rune(text)
	if int64(len(runes)) <= maxLength {
		return backing.Set(ctx, "truncated", text)
	}
	return backing.Set(ctx, "truncated", string(runes[:maxLength])+suffix)
}
