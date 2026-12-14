//ff:func feature=response type=util control=sequence
//ff:what JSONStatus — do: 상태 번호를 정한 JSON 응답 (성공 응답이 둘 이상인 op)
package response

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// JSONStatus is JSON with an explicit status, for an operation with more than
// one success response:
//
//	{status: 202, body: {job: 맥락["job"]}} 로 `response`.`JSONStatus` 한다
//
// Inputs: status (int64, 100–599, required) and body (map[string]any,
// optional — missing or nil is the empty object). The status lives outside
// the body, so no body field name is reserved.
func JSONStatus(ctx toulmin.Context, backing toulmin.Backing) error {
	status, err := toulmin.Arg[int64](ctx, backing, "status")
	if err != nil {
		return err
	}
	if status < 100 || status > 599 {
		return fmt.Errorf("response: JSONStatus: status %d is not an HTTP status", status)
	}
	body, err := toulmin.OptArg[map[string]any](ctx, backing, "body")
	if err != nil {
		return err
	}
	if body == nil {
		body = map[string]any{}
	}
	setKind(ctx, Value{Kind: KindJSON, Status: int(status), Body: body})
	return nil
}
