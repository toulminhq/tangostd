//ff:func feature=moderate type=util control=sequence
//ff:what TestArgNum — argNum accepts float64, int64 and int, rejects missing, non-numeric and non-finite inputs
package moderate

import (
	"math"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestArgNum(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(v any) toulmin.Backing { return toulmin.Backing{toulmin.InSpec{Name: "n", Value: v}} }
	if got, err := argNum(ctx, in(0.25), "n"); err != nil || got != 0.25 {
		t.Fatalf("float64: %v, %v", got, err)
	}
	if got, err := argNum(ctx, in(int64(3)), "n"); err != nil || got != 3 {
		t.Fatalf("int64: %v, %v", got, err)
	}
	if got, err := argNum(ctx, in(7), "n"); err != nil || got != 7 {
		t.Fatalf("int: %v, %v", got, err)
	}
	if _, err := argNum(ctx, in("x"), "n"); err == nil {
		t.Fatal("string: want error")
	}
	if _, err := argNum(ctx, in(math.NaN()), "n"); err == nil {
		t.Fatal("NaN: want error")
	}
	if _, err := argNum(ctx, in(math.Inf(-1)), "n"); err == nil {
		t.Fatal("-Inf: want error")
	}
	if _, err := argNum(ctx, nil, "n"); err == nil {
		t.Fatal("missing: want error")
	}
}
