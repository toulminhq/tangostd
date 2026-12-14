//ff:func feature=response type=util control=sequence
//ff:what Redirect — do: location 으로 보내는 3xx 응답 (기본 302)
package response

import (
	"fmt"
	"net/http"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// Redirect answers a redirect to location (string, required, non-empty) with
// status (int64, optional: 301, 302, 303, 307 or 308; default 302):
//
//	{location: 맥락["url"], status: 303} 로 `response`.`Redirect` 한다
func Redirect(ctx toulmin.Context, backing toulmin.Backing) error {
	location, err := toulmin.Arg[string](ctx, backing, "location")
	if err != nil {
		return err
	}
	if location == "" {
		return fmt.Errorf("response: Redirect: location is empty")
	}
	status, err := toulmin.OptArg[int64](ctx, backing, "status")
	if err != nil {
		return err
	}
	if status == 0 {
		status = http.StatusFound
	}
	if !isRedirectStatus(status) {
		return fmt.Errorf("response: Redirect: status %d is not 301, 302, 303, 307 or 308", status)
	}
	setKind(ctx, Value{Kind: KindRedirect, Status: int(status), Location: location})
	return nil
}
