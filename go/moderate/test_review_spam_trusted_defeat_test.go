//ff:func feature=moderate type=engine control=sequence
//ff:what TestReview_SpamTrustedDefeat — tests trusted user defeats spam rebuttal
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestReview_SpamTrustedDefeat(t *testing.T) {
	cb := &ClassifierSpec{Classifier: &mockClassifier{scores: map[string]float64{"spam": 0.9}}}

	g := toulmin.NewGraph("test:trusted-defeat")
	verified := g.Rule(IsVerifiedUser).With(toulmin.InSpec{Name: "verified", Path: []string{"author", "Verified"}})
	spam := g.Counter(ContainsSpam).With(toulmin.InSpec{Name: "body", Path: []string{"body"}}).With(cb)
	trusted := g.Except(IsTrustedUser).With(toulmin.InSpec{Name: "trust-score", Path: []string{"author", "TrustScore"}}).With(&TrustScoreSpec{MinScore: 0.9})
	spam.Attacks(verified)
	trusted.Attacks(spam)

	mod := NewModerator(g)
	content := &Content{Body: "looks like spam"}
	ctx := &ContentContext{Author: &Author{Verified: true, TrustScore: 0.95}, Channel: &Channel{}}

	result, err := mod.Review(content, ctx)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if result.Action == ActionBlock {
		t.Error("expected not block (trusted defeats spam)")
	}
}
