//ff:func feature=moderate type=rule control=sequence
//ff:what TestContainsHateSpeechRule — hate_speech score above the threshold → +1, at or below → -1 (score as evidence); classifier via spec or input; errors → -1
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestContainsHateSpeechRule(t *testing.T) {
	ctx := toulmin.NewContext()
	body := toulmin.InSpec{Name: "body", Value: "text"}
	cls := func(score float64) *mockClassifier {
		return &mockClassifier{scores: map[string]float64{"hate_speech": score}}
	}
	if v, ev := ContainsHateSpeech(ctx, toulmin.Backing{body, &ClassifierSpec{Classifier: cls(0.81)}}); v != 1 || ev != 0.81 {
		t.Fatalf("above: %v, %v", v, ev)
	}
	if v, ev := ContainsHateSpeech(ctx, toulmin.Backing{toulmin.InSpec{Name: "classifier", Value: cls(0.8)}, body}); v != -1 || ev != 0.8 {
		t.Fatalf("at threshold: %v, %v", v, ev)
	}
	if v, ev := ContainsHateSpeech(ctx, toulmin.Backing{body}); v != -1 || ev == nil {
		t.Fatalf("no classifier: %v, %v", v, ev)
	}
}
