//ff:func feature=google type=util control=sequence
//ff:what TestCheckClaims — 통과하면 sub·소문자 email·표시 이름(없으면 local part, 100자로 자름)을 내고, 그래프 평가 오류는 그대로 낸다
package google

import (
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestCheckClaims covers checkClaims' accepting path (name kept, name
// missing, name too long) and a graph evaluation error. Each rejection is
// covered by TestCheckClaimsMessages.
func TestCheckClaims(t *testing.T) {
	got, err := checkClaims(validInfo(), testClientID)
	if err != nil {
		t.Fatal(err)
	}
	if got["sub"] != "1234567890" || got["email"] != "person@gmail.com" || got["display-name"] != "홍길동" {
		t.Errorf("identity = %v", got)
	}

	info := validInfo()
	info["name"] = "  "
	if got, err := checkClaims(info, testClientID); err != nil || got["display-name"] != "person" {
		t.Errorf("no name: (%v, %v), want the email local part", got, err)
	}

	info["name"] = strings.Repeat("가", 150)
	if got, err := checkClaims(info, testClientID); err != nil || got["display-name"] != strings.Repeat("가", 100) {
		t.Errorf("long name: (%v, %v), want 100 runes", got, err)
	}

	ok := func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil }
	no := func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil }
	cyclic := toulmin.NewGraph("cyclic")
	a, b := cyclic.Rule(ok), cyclic.Counter(no)
	a.Attacks(b)
	b.Attacks(a)
	saved := claimsGraph
	claimsGraph = cyclic
	t.Cleanup(func() { claimsGraph = saved })
	if got, err := checkClaims(validInfo(), testClientID); err == nil || got != nil {
		t.Errorf("evaluation error: got (%v, %v), want an error", got, err)
	}
}
