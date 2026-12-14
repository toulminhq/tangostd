//ff:func feature=policy type=util control=iteration dimension=1
//ff:what TestScalarArg — 입력을 비교 형태로 읽고, nil은 "", 빠진 입력이나 문자열·수가 아닌 값은 오류
package policy

import (
	"encoding/json"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestScalarArg covers every branch of scalarArg: a missing input, a nil
// value, a value that is not a string or number, and scalar values.
func TestScalarArg(t *testing.T) {
	in := func(v any) toulmin.Backing { return toulmin.Backing{toulmin.InSpec{Name: "id", Value: v}} }
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    string
		wantErr bool
	}{
		{"missing", nil, "", true},
		{"nil", in(nil), "", false},
		{"not scalar", in([]string{"a"}), "", true},
		{"string", in("u1"), "u1", false},
		{"int64", in(int64(5)), "5", false},
		{"json.Number", in(json.Number("5")), "5", false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, err := scalarArg(toulmin.NewContext(), c.backing, "id")
			if (err != nil) != c.wantErr || got != c.want {
				t.Errorf("scalarArg = (%q, %v), want (%q, wantErr %v)", got, err, c.want, c.wantErr)
			}
		})
	}
}
