//ff:func feature=moderate type=util control=sequence
//ff:what TestSpecOf — specOf finds a typed Spec by type wherever it sits, and reports none when absent
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSpecOf(t *testing.T) {
	ts := &TrustScoreSpec{MinScore: 0.9}
	backing := toulmin.Backing{toulmin.InSpec{Name: "trust-score", Value: 0.5}, ts}
	if got, ok := specOf[*TrustScoreSpec](backing); !ok || got != ts {
		t.Fatalf("found: %v, %v", got, ok)
	}
	if got, ok := specOf[*MinPostsSpec](backing); ok || got != nil {
		t.Fatalf("absent: %v, %v", got, ok)
	}
	if _, ok := specOf[*TrustScoreSpec](nil); ok {
		t.Fatal("nil backing: want not found")
	}
}
