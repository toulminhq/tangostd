//ff:func feature=authz type=util control=sequence
//ff:what TestInit — 정책 등록과 초기화 실패 시 기존 권한 폐기 확인
package authz

import (
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"testing"
)

func TestInit(t *testing.T) {
	t.Setenv("DISABLE_AUTHZ", "")
	if err := Init(func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil }, nil); err != nil {
		t.Fatal(err)
	}
	if err := Init(nil, nil); err == nil || globalPolicy != nil {
		t.Fatal("missing policy must clear authorization")
	}
}
