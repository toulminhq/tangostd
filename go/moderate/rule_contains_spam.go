//ff:func feature=moderate type=rule control=sequence
//ff:what ContainsSpam — rule: 분류기가 입력 body 의 spam 점수를 0.7 초과로 내면 +1, 아니면 -1 (근거는 점수)
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// ContainsSpam is a rule: +1 when the classifier scores the input body above 0.7
// for "spam", -1 otherwise; the evidence is the score. The classifier is a
// *ClassifierSpec anywhere in backing (TANGO 기준 clause or Go .With); without
// one it is the input classifier (also accepted as the typed Spec
// ClassifierSpec). A missing or mistyped input, or a nil classifier, is -1
// with the error as evidence.
func ContainsSpam(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return classificationExceeds(ctx, append(toulmin.Backing{
		toulmin.InSpec{Name: "category", Value: "spam"},
		toulmin.InSpec{Name: "threshold", Value: 0.7},
	}, backing...))
}
