//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what missingInputs — 시험 도우미: 입력을 하나씩 빼고 부르면 fn 이 모두 오류인지 확인한다
package mfa

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func missingInputs(t *testing.T, fn func(toulmin.Context, toulmin.Backing) error, all toulmin.Backing) {
	t.Helper()
	for i := range all {
		if err := fn(toulmin.NewContext(), append(append(toulmin.Backing{}, all[:i]...), all[i+1:]...)); err == nil {
			t.Fatalf("expected error without %s", all[i].(toulmin.InSpec).Name)
		}
	}
}
