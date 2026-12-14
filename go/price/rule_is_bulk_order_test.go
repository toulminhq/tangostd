//ff:func feature=price type=rule control=iteration dimension=1
//ff:what TestIsBulkOrderInputs — IsBulkOrder의 입력 오류·BulkOrderSpec 경로·min-quantity 입력 경로
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsBulkOrderInputs covers every branch of IsBulkOrder: a missing or
// non-numeric quantity, the minimum from a typed *BulkOrderSpec (above,
// equal, below), the minimum from the min-quantity input (int64 literal,
// missing), and quantity read as an int from a ctx path.
func TestIsBulkOrderInputs(t *testing.T) {
	qty := toulmin.InSpec{Name: "quantity", Value: int64(50)}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"missing quantity", toulmin.Backing{&BulkOrderSpec{MinQuantity: 10}}, -1, true},
		{"non-numeric quantity", toulmin.Backing{toulmin.InSpec{Name: "quantity", Value: "many"}, &BulkOrderSpec{MinQuantity: 10}}, -1, true},
		{"spec above", toulmin.Backing{qty, &BulkOrderSpec{MinQuantity: 10}}, 1, false},
		{"spec equal", toulmin.Backing{qty, &BulkOrderSpec{MinQuantity: 50}}, 1, false},
		{"spec below", toulmin.Backing{qty, &BulkOrderSpec{MinQuantity: 51}}, -1, false},
		{"min-quantity input above", toulmin.Backing{qty, toulmin.InSpec{Name: "min-quantity", Value: int64(50)}}, 1, false},
		{"min-quantity input below", toulmin.Backing{qty, toulmin.InSpec{Name: "min-quantity", Value: int64(100)}}, -1, false},
		{"min-quantity input missing", toulmin.Backing{qty}, -1, true},
		{"quantity int from ctx path", toulmin.Backing{
			toulmin.InSpec{Name: "quantity", Path: []string{"quantity"}},
			&BulkOrderSpec{MinQuantity: 100},
		}, 1, false},
	}
	ctx := toulmin.NewContext()
	ctx.Set("quantity", 100)
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsBulkOrder(ctx, c.backing)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
