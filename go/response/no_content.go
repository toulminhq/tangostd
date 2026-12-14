//ff:func feature=response type=util control=sequence
//ff:what NoContent — do: 본문 없는 204 응답
package response

import (
	"net/http"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// NoContent answers 204 No Content (Kind KindNoContent), keeping added
// headers and cookies. It takes no inputs.
func NoContent(ctx toulmin.Context, _ toulmin.Backing) error {
	setKind(ctx, Value{Kind: KindNoContent, Status: http.StatusNoContent})
	return nil
}
