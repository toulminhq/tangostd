//ff:func feature=feature type=util control=sequence
//ff:what TestSpecOf — specOf finds a typed Spec by type wherever it sits, and reports none when absent
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSpecOf(t *testing.T) {
	rs := &RegionSpec{Region: "KR"}
	specs := toulmin.Specs{toulmin.InSpec{Name: "user-region", Value: "KR"}, rs}
	if got, ok := specOf[*RegionSpec](specs); !ok || got != rs {
		t.Fatalf("found: %v, %v", got, ok)
	}
	if got, ok := specOf[*PercentageSpec](specs); ok || got != nil {
		t.Fatalf("absent: %v, %v", got, ok)
	}
	if _, ok := specOf[*RegionSpec](nil); ok {
		t.Fatal("nil specs: want not found")
	}
}
