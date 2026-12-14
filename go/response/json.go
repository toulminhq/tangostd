//ff:func feature=response type=util control=iteration dimension=1
//ff:what JSON — do: 인자 객체 전체를 JSON 응답 본문으로 맥락["response"] 에 둔다 (상태는 다리가 고름)
package response

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// JSON is the TANGO success-response do:
//
//	{user: 맥락["user"]} 로 `response`.`JSON` 한다
//
// The whole argument object is the response body: each input name is a body
// field and its value (a ctx reference resolved now, or a literal) the field
// value. A ctx reference that is absent becomes nil (JSON null). It sets the
// response to Kind KindJSON, Status 0 (the host answers with the operation's
// OpenAPI success status) and that Body, keeping added headers and cookies,
// and returns nil — it does not stop the workflow. Outputs are ignored.
func JSON(ctx toulmin.Context, backing toulmin.Backing) error {
	body := map[string]any{}
	for _, sp := range backing {
		in, ok := sp.(toulmin.InSpec)
		if !ok {
			continue
		}
		body[in.Name], _ = backing.Get(ctx, in.Name)
	}
	setKind(ctx, Value{Kind: KindJSON, Body: body})
	return nil
}
