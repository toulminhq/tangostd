//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsInRole_ValueTypes — IsInRole: 역할 값의 타입이 달라도 값이 같으면 +1, 다른 값·nil·빈 값은 -1
package policy

import (
	"encoding/json"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsInRole_ValueTypes(t *testing.T) {
	ctx := toulmin.NewContext()
	user := toulmin.InSpec{Name: "user", Value: &testUser{ID: "u1"}}
	cases := []struct {
		name       string
		have, want any
		spec       *RoleSpec
		result     float64
	}{
		{"int64 = string", int64(2), "2", nil, 1},
		{"int = json.Number", 2, json.Number("2"), nil, 1},
		{"int64 = RoleSpec", int64(2), nil, &RoleSpec{Role: "2"}, 1},
		{"string = string", "admin", "admin", nil, 1},
		{"int64 != other string", int64(2), "3", nil, -1},
		{"name != number", "admin", int64(1), nil, -1},
		{"empty both", "", "", nil, -1},
		{"empty RoleSpec", "", nil, &RoleSpec{}, -1},
		{"nil user-role", nil, "admin", nil, -1},
	}
	for _, c := range cases {
		backing := toulmin.Backing{user, toulmin.InSpec{Name: "user-role", Value: c.have}}
		if c.spec != nil {
			backing = append(backing, c.spec)
		} else {
			backing = append(backing, toulmin.InSpec{Name: "role", Value: c.want})
		}
		got, ev := IsInRole(ctx, backing)
		if got != c.result || ev != nil {
			t.Errorf("%s: got (%v, %v), want %v", c.name, got, ev, c.result)
		}
	}
}
