//ff:func feature=expression type=util control=sequence
//ff:what TestEach — 실행 순서와 맥락 격리, 오류 전파 및 잘못된 입력 검사
package expression

import (
	"errors"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"testing"
)

func TestEach(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("items", []int{1, 2, 3})
	stop := errors.New("stop")
	calls := 0
	do := func(c toulmin.Context, b toulmin.Backing) error {
		calls++
		if _, ok := c.Get("seen"); ok {
			t.Fatal("leaked state")
		}
		c.Set("seen", true)
		n, err := toulmin.Arg[int](c, b, "item")
		if err != nil || n != calls {
			t.Fatalf("item %v: %v", n, err)
		}
		if n == 2 {
			return stop
		}
		return nil
	}
	b := toulmin.Backing{toulmin.InSpec{Name: "items", Path: []string{"items"}}, toulmin.InSpec{Name: "do", Value: do}}
	if err := Each(ctx, b); !errors.Is(err, stop) || calls != 2 {
		t.Fatalf("calls %d: %v", calls, err)
	}
	ctx.Set("items", []int(nil))
	if err := Each(ctx, b); err != nil || calls != 2 {
		t.Fatal(err)
	}
	ctx.Set("items", map[string]int{})
	if Each(ctx, b) == nil {
		t.Fatal("accepted unordered map")
	}
	ctx.Set("items", [1]int{1})
	calls = 0
	if err := Each(ctx, b); err != nil || calls != 1 {
		t.Fatal(err)
	}
	b[1] = toulmin.InSpec{Name: "do", Value: "missing"}
	if Each(ctx, b) == nil {
		t.Fatal("accepted invalid callback")
	}
}
