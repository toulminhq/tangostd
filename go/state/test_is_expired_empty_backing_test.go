//ff:func feature=state type=rule control=sequence
//ff:what TestIsExpired_EmptyBacking — tests IsExpired returns -1 with an input error when no expiry is given
package state

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsExpired_EmptyBacking(t *testing.T) {
	ctx := toulmin.NewContext()
	got, evidence := IsExpired(ctx, toulmin.Backing{})
	if got != -1 {
		t.Errorf("expected -1 when backing is empty, got %v", got)
	}
	if _, ok := evidence.(error); !ok {
		t.Errorf("expected input error evidence, got %v", evidence)
	}
}
