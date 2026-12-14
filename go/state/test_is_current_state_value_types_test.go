//ff:func feature=state type=rule control=iteration dimension=1
//ff:what TestIsCurrentState_ValueTypes — IsCurrentState: 상태 값의 타입이 달라도 값이 같으면 +1, 다른 값·nil·빈 값은 -1, 다른 타입은 입력 오류
package state

import (
	"encoding/json"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsCurrentState_ValueTypes(t *testing.T) {
	ctx := toulmin.NewContext()
	cases := []struct {
		name          string
		from, current any
		want          float64
		wantErr       bool
	}{
		{"int64 = string", int64(2), "2", 1, false},
		{"int = json.Number", 2, json.Number("2"), 1, false},
		{"string = string", "pending", "pending", 1, false},
		{"int64 != other int", int64(2), 3, -1, false},
		{"empty both", "", "", -1, false},
		{"nil both", nil, nil, -1, false},
		{"bool from", false, "false", -1, true},
		{"bool current-state", "true", true, -1, true},
	}
	for _, c := range cases {
		got, ev := IsCurrentState(ctx, toulmin.Backing{toulmin.InSpec{Name: "from", Value: c.from}, toulmin.InSpec{Name: "current-state", Value: c.current}})
		_, isErr := ev.(error)
		if got != c.want || isErr != c.wantErr || (!c.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", c.name, got, ev, c.want, c.wantErr)
		}
	}
}
