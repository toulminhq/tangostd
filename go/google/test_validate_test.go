//ff:func feature=google type=util control=sequence
//ff:what validate — 시험 도우미: ValidateClaims 를 부르고 google 출력을 돌려준다
package google

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func validate(t *testing.T, info map[string]any) (map[string]any, error) {
	t.Helper()
	ctx := toulmin.NewContext()
	err := ValidateClaims(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "tokeninfo", Value: info},
		toulmin.InSpec{Name: "client-id-env", Value: "TANGOSTD_GOOGLE_TEST_CLIENT_ID"},
		toulmin.OutSpec{Name: "google", Path: []string{"g"}},
	})
	g, _ := ctx.Get("g")
	m, _ := g.(map[string]any)
	return m, err
}
