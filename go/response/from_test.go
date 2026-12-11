//ff:func feature=response type=util control=sequence
//ff:what TestFrom — 없으면 false, 다른 값이면 false, Value 면 그 값
package response

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFrom(t *testing.T) {
	ctx := toulmin.NewContext()
	if _, ok := From(ctx); ok {
		t.Fatal("empty ctx: want false")
	}
	ctx.Set("response", map[string]any{})
	if _, ok := From(ctx); ok {
		t.Fatal("other value: want false")
	}
	ctx.Set("response", Value{Kind: KindJSON})
	if v, ok := From(ctx); !ok || v.Kind != KindJSON {
		t.Fatalf("got %#v %v", v, ok)
	}
}
