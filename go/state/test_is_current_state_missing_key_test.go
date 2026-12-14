//ff:func feature=state type=rule control=sequence
//ff:what TestIsCurrentState_MissingKey — tests IsCurrentState when context keys are absent
package state

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsCurrentState_MissingKey(t *testing.T) {
	ctx := toulmin.NewContext()
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "from", Path: []string{"from"}},
		toulmin.InSpec{Name: "current-state", Path: []string{"currentState"}},
	}
	got, evidence := IsCurrentState(ctx, backing)
	if got != -1 {
		t.Errorf("expected -1 when both keys are absent, got %v", got)
	}
	if _, ok := evidence.(error); !ok {
		t.Errorf("expected input error evidence, got %v", evidence)
	}
}
