//ff:func feature=moderate type=rule control=sequence
//ff:what ContainsHateSpeech — rule: 분류기가 입력 body 의 hate_speech 점수를 0.8 초과로 내면 +1, 아니면 -1 (근거는 점수)
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// ContainsHateSpeech is a rule: +1 when the classifier scores the input body above 0.8
// for "hate_speech", -1 otherwise; the evidence is the score. The classifier is a
// *ClassifierSpec anywhere in specs (TANGO 기준 clause or Go .With); without
// one it is the input classifier (also accepted as the typed Spec
// ClassifierSpec). A missing or mistyped input, or a nil classifier, is -1
// with the error as evidence.
func ContainsHateSpeech(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	score, err := classify(ctx, specs, "hate_speech")
	if err != nil {
		return -1, err
	}
	if score <= 0.8 {
		return -1, score
	}
	return 1, score
}
