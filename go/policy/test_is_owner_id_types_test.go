//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsOwner_IDTypes — IsOwner: int64·int·string·json.Number 조합은 값이 같을 때만 +1, 다른 값·nil·빈 값·다른 타입은 -1
package policy

import (
	"encoding/json"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsOwner_IDTypes(t *testing.T) {
	ctx := toulmin.NewContext()
	user := toulmin.InSpec{Name: "user", Value: &testUser{ID: "5"}}
	cases := []struct {
		name      string
		id, owner any
		want      float64
		wantErr   bool
	}{
		{"int64 = int64", int64(5), int64(5), 1, false},
		{"int64 = string", int64(5), "5", 1, false},
		{"string = int64", "5", int64(5), 1, false},
		{"int64 = json.Number", int64(5), json.Number("5"), 1, false},
		{"json.Number = string", json.Number("5"), "5", 1, false},
		{"int = int64", 5, int64(5), 1, false},
		{"int = string", 5, "5", 1, false},
		{"int = json.Number", 5, json.Number("5"), 1, false},
		{"big int64 = string", int64(9007199254740993), "9007199254740993", 1, false},
		{"big int64 != neighbour json.Number", int64(9007199254740993), json.Number("9007199254740992"), -1, false},
		{"int64 != other int64", int64(5), int64(6), -1, false},
		{"int64 != other string", int64(5), "6", -1, false},
		{"int != other json.Number", 5, json.Number("6"), -1, false},
		{"string case differs", "u1", "U1", -1, false},
		{"leading zero is not 5", int64(5), "05", -1, false},
		{"decimal text is not 5", int64(5), "5.0", -1, false},
		{"exponent text is not 5", int64(5), json.Number("5e0"), -1, false},
		{"spaces are not trimmed", int64(5), " 5", -1, false},
		{"nil both", nil, nil, -1, false},
		{"empty both", "", "", -1, false},
		{"nil vs empty", nil, "", -1, false},
		{"nil vs 0", nil, int64(0), -1, false},
		{"bool id", true, "true", -1, true},
		{"bool owner", "true", true, -1, true},
	}
	for _, c := range cases {
		got, ev := IsOwner(ctx, toulmin.Backing{user, toulmin.InSpec{Name: "user-id", Value: c.id}, toulmin.InSpec{Name: "resource-owner", Value: c.owner}})
		_, isErr := ev.(error)
		if got != c.want || isErr != c.wantErr || (!c.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", c.name, got, ev, c.want, c.wantErr)
		}
	}
}
