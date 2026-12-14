//ff:func feature=response type=util control=sequence
//ff:what TestOptBool — 없으면 기본값, 있으면 그 값, 타입 오류
package response

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestOptBool(t *testing.T) {
	ctx := toulmin.NewContext()
	if v, err := optBool(ctx, nil, "s", true); !v || err != nil {
		t.Fatalf("missing: %v %v", v, err)
	}
	if v, err := optBool(ctx, toulmin.Backing{toulmin.InSpec{Name: "s", Value: false}}, "s", true); v || err != nil {
		t.Fatalf("false: %v %v", v, err)
	}
	if _, err := optBool(ctx, toulmin.Backing{toulmin.InSpec{Name: "s", Value: "no"}}, "s", true); err == nil {
		t.Fatal("want type error")
	}
}
