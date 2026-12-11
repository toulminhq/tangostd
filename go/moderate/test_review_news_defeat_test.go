//ff:func feature=moderate type=engine control=sequence
//ff:what TestReview_NewsDefeat — tests news context defeats hate speech rebuttal
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestReview_NewsDefeat(t *testing.T) {
	cb := &ClassifierSpec{Classifier: &mockClassifier{scores: map[string]float64{"hate_speech": 0.95}}}

	g := toulmin.NewGraph("test:news-defeat")
	verified := g.Rule(IsVerifiedUser).With(toulmin.InSpec{Name: "verified", Path: []string{"author", "Verified"}})
	hate := g.Counter(ContainsHateSpeech).With(toulmin.InSpec{Name: "body", Path: []string{"body"}}).With(cb)
	news := g.Except(IsNewsContext).With(toulmin.InSpec{Name: "channel-type", Path: []string{"channel", "Type"}})
	hate.Attacks(verified)
	news.Attacks(hate)

	mod := NewModerator(g)
	content := &Content{Body: "news quote with hate speech"}
	ctx := &ContentContext{Author: &Author{Verified: true}, Channel: &Channel{Type: "news"}}

	result, err := mod.Review(content, ctx)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if result.Action == ActionBlock {
		t.Error("expected not block (news defeats hate)")
	}
}
