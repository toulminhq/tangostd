//ff:func feature=moderate type=rule control=sequence
//ff:what TestContainsSpam_Branches — no classifier, non-string body, and below-threshold score give -1
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestContainsSpam_Branches(t *testing.T) {
	body := toulmin.InSpec{Name: "body", Path: []string{"body"}}
	t.Run("NoClassifier", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("body", "test")
		got, ev := ContainsSpam(ctx, toulmin.Backing{body})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})

	t.Run("NonStringBody", func(t *testing.T) {
		cb := &ClassifierSpec{Classifier: &mockClassifier{scores: map[string]float64{"spam": 0.9}}}
		ctx := toulmin.NewContext()
		ctx.Set("body", 123)
		got, ev := ContainsSpam(ctx, toulmin.Backing{body, cb})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})

	t.Run("BelowThreshold", func(t *testing.T) {
		cb := &ClassifierSpec{Classifier: &mockClassifier{scores: map[string]float64{"spam": 0.2}}}
		ctx := toulmin.NewContext()
		ctx.Set("body", "test")
		got, _ := ContainsSpam(ctx, toulmin.Backing{body, cb})
		if got != -1 {
			t.Errorf("got %v, want -1", got)
		}
	})
}
