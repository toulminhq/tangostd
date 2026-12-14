//ff:func feature=moderate type=rule control=sequence
//ff:what TestClassificationExceeds — independent criteria and fixed named defaults
package moderate

import (
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"testing"
)

func TestClassificationExceeds(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("cutoff", 0.75)
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "body", Value: "text"},
		&ClassifierSpec{Classifier: &mockClassifier{scores: map[string]float64{"custom": 0.75, "spam": 0.71}}},
		toulmin.InSpec{Name: "category", Value: "custom"},
		toulmin.InSpec{Name: "threshold", Path: []string{"cutoff"}},
	}
	if v, e := classificationExceeds(ctx, backing); v != -1 || e != 0.75 {
		t.Fatal(v, e)
	}
	if v, e := ContainsSpam(ctx, backing); v != 1 || e != 0.71 {
		t.Fatal(v, e)
	}
	ctx.Set("cutoff", 0.74)
	if v, e := classificationExceeds(ctx, backing); v != 1 || e != 0.75 {
		t.Fatal(v, e)
	}
	if v, e := classificationExceeds(ctx, backing[:3]); v != -1 || e == nil {
		t.Fatal(v, e)
	}
	if v, e := classificationExceeds(ctx, backing[:2]); v != -1 || e == nil {
		t.Fatal(v, e)
	}
}
