//ff:func feature=google type=util control=sequence
//ff:what TestValidateClaimsOutput — 통과한 신원을 google 출력에 쓴다
package google

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestValidateClaimsOutput calls ValidateClaims directly on an accepted
// tokeninfo and reads the google output it writes.
func TestValidateClaimsOutput(t *testing.T) {
	t.Setenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", testClientID)
	ctx := toulmin.NewContext()
	err := ValidateClaims(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "tokeninfo", Value: validInfo()},
		toulmin.InSpec{Name: "client-id-env", Value: "TANGOSTD_GOOGLE_TEST_CLIENT_ID"},
		toulmin.OutSpec{Name: "google", Path: []string{"g"}},
	})
	if err != nil {
		t.Fatal(err)
	}
	g, _ := ctx.Get("g")
	m, ok := g.(map[string]any)
	if !ok || m["sub"] != "1234567890" || m["email"] != "person@gmail.com" {
		t.Errorf("google = %#v", g)
	}
}
