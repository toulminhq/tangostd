//ff:func feature=moderate type=rule control=sequence
//ff:what TestContainsSpam — tests ContainsSpam reading body through an InSpec ctx path, classifier as ClassifierSpec
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestContainsSpam(t *testing.T) {
	cb := &ClassifierSpec{Classifier: &mockClassifier{scores: map[string]float64{"spam": 0.9}}}
	ctx := toulmin.NewContext()
	ctx.Set("body", "test")
	got, _ := ContainsSpam(ctx, toulmin.Backing{toulmin.InSpec{Name: "body", Path: []string{"body"}}, cb})
	if got != 1 {
		t.Errorf("got %v, want 1", got)
	}
}
