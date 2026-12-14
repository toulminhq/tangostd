//ff:func feature=moderate type=rule control=sequence
//ff:what ContainsHateSpeech — rule: 분류기가 입력 body 의 hate_speech 점수를 0.8 초과로 내면 +1, 아니면 -1 (근거는 점수)
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// ContainsHateSpeech is a rule: +1 when the classifier scores the input body above 0.8
// for "hate_speech", -1 otherwise; the evidence is the score. The classifier is a
// *ClassifierSpec anywhere in backing (TANGO 기준 clause or Go .With); without
// one it is the input classifier (also accepted as the typed Spec
// ClassifierSpec). A missing or mistyped input, or a nil classifier, is -1
// with the error as evidence.
func ContainsHateSpeech(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return classificationExceeds(ctx, append(toulmin.Backing{
		toulmin.InSpec{Name: "category", Value: "hate_speech"},
		toulmin.InSpec{Name: "threshold", Value: 0.8},
	}, backing...))
}
