//ff:func feature=policy type=util control=iteration dimension=1
//ff:what TestSameIP — 같은 주소의 다른 표기(IPv4-mapped, 대소문자)는 같고, 다른 주소·빈 값·IP 아닌 다른 문자열은 다르다
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSameIP(t *testing.T) {
	cases := []struct {
		a, b string
		want bool
	}{
		{"10.0.0.1", "10.0.0.1", true},
		{"10.0.0.1", "::ffff:10.0.0.1", true},
		{"2001:DB8::1", "2001:db8::1", true},
		{"10.0.0.1", "10.0.0.2", false},
		{"", "", false},
		{"10.0.0.1", "", false},
		{"localhost", "localhost", true},
		{"localhost", "127.0.0.1", false},
	}
	for _, c := range cases {
		if got := sameIP(c.a, c.b); got != c.want {
			t.Errorf("sameIP(%q, %q) = %v, want %v", c.a, c.b, got, c.want)
		}
	}
	ctx := toulmin.NewContext()
	block := &IPListSpec{Purpose: "block", List: []string{"10.0.0.1"}}
	if v, _ := IsIPInList(ctx, toulmin.Backing{block, toulmin.InSpec{Name: "client-ip", Value: "::ffff:10.0.0.1"}}); v != 1 {
		t.Errorf("mapped spelling escaped the block list: %v", v)
	}
	if v, _ := IsIPInList(ctx, toulmin.Backing{toulmin.InSpec{Name: "list", Value: []string{""}}, toulmin.InSpec{Name: "client-ip", Value: ""}}); v != -1 {
		t.Errorf("empty client-ip matched an empty entry: %v", v)
	}
}
