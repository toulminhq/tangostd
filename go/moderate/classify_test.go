//ff:func feature=moderate type=util control=sequence
//ff:what TestClassify — classify scores body with ClassifierSpec (by type) or input classifier; missing body/classifier and nil classifier are errors
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestClassify(t *testing.T) {
	ctx := toulmin.NewContext()
	mc := &mockClassifier{scores: map[string]float64{"spam": 0.9}}
	body := toulmin.InSpec{Name: "body", Value: "buy now"}
	if got, err := classify(ctx, toulmin.Backing{body, &ClassifierSpec{Classifier: mc}}, "spam"); err != nil || got != 0.9 {
		t.Fatalf("spec: %v, %v", got, err)
	}
	if got, err := classify(ctx, toulmin.Backing{toulmin.InSpec{Name: "classifier", Value: mc}, body}, "nsfw"); err != nil || got != 0 {
		t.Fatalf("input: %v, %v", got, err)
	}
	if _, err := classify(ctx, toulmin.Backing{body}, "spam"); err == nil {
		t.Fatal("no classifier: want error")
	}
	if _, err := classify(ctx, toulmin.Backing{body, toulmin.InSpec{Name: "classifier", Value: nil}}, "spam"); err == nil {
		t.Fatal("nil classifier: want error")
	}
	if _, err := classify(ctx, toulmin.Backing{body, &ClassifierSpec{}}, "spam"); err == nil {
		t.Fatal("nil ClassifierSpec.Classifier: want error")
	}
	if _, err := classify(ctx, toulmin.Backing{&ClassifierSpec{Classifier: mc}}, "spam"); err == nil {
		t.Fatal("no body: want error")
	}
}
