//ff:func feature=moderate type=rule control=sequence
//ff:what IsTrustedUser — rule: 입력 trust-score 가 기준 점수(TrustScoreSpec 또는 입력 min-score) 이상이면 +1, 아니면 -1
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsTrustedUser is a rule: +1 when the input trust-score is at least the
// minimum score, -1 otherwise. The minimum comes from a *TrustScoreSpec
// anywhere in backing (TANGO 기준 clause or Go .With); without one it is the
// input min-score (also accepted as the typed Spec TrustScoreSpec). Both
// numbers accept float64, int64 or int. A missing or mistyped input is -1
// with the input error as evidence. With Moderator, bind trust-score to the
// author: InSpec{Name: "trust-score", Path: []string{"author", "TrustScore"}}.
func IsTrustedUser(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	score, err := argNum(ctx, backing, "trust-score")
	if err != nil {
		return -1, err
	}
	var minScore float64
	if ts, ok := specOf[*TrustScoreSpec](backing); ok {
		minScore = ts.MinScore
	} else if minScore, err = argNum(ctx, backing, "min-score"); err != nil {
		return -1, err
	}
	if score < minScore {
		return -1, nil
	}
	return 1, nil
}
