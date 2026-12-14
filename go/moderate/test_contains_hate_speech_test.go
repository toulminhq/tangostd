//ff:func feature=moderate type=rule control=sequence
//ff:what TestContainsHateSpeech — tests ContainsHateSpeech reading body through an InSpec ctx path, classifier as ClassifierSpec
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestContainsHateSpeech(t *testing.T) {
	cb := &ClassifierSpec{Classifier: &mockClassifier{scores: map[string]float64{"hate_speech": 0.95}}}
	ctx := toulmin.NewContext()
	ctx.Set("body", "test")
	got, _ := ContainsHateSpeech(ctx, toulmin.Backing{toulmin.InSpec{Name: "body", Path: []string{"body"}}, cb})
	if got != 1 {
		t.Errorf("got %v, want 1", got)
	}
}
