//ff:func feature=response type=util control=sequence
//ff:what TestSetKind — 새 종류 Value 를 두되 기존 Headers·Cookies 를 이어받음
package response

import (
	"net/http"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSetKind(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("response", Value{Kind: KindJSON, Body: map[string]any{"a": 1}, Headers: http.Header{"X": {"1"}}, Cookies: []*http.Cookie{{Name: "c"}}})
	setKind(ctx, Value{Kind: KindNoContent, Status: 204})
	got, _ := From(ctx)
	if got.Kind != KindNoContent || got.Body != nil || got.Headers.Get("X") != "1" || len(got.Cookies) != 1 {
		t.Fatalf("got %#v", got)
	}
}
