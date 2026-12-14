//ff:func feature=feature type=engine control=sequence
//ff:what EvaluateTrace: 피처 판정 + 근거
package feature

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// EvaluateTrace returns the feature evaluation result with trace.
func (f *Flags) EvaluateTrace(name string, uctx *UserContext) (*FeatureResult, error) {
	g, ok := f.features[name]
	if !ok {
		return nil, fmt.Errorf("feature not registered: %s", name)
	}
	ctx := buildFeatureContext(name, uctx)
	results, err := g.Evaluate(ctx, toulmin.EvalOption{Trace: true})
	if err != nil {
		return nil, err
	}
	verdict, trace := flagVerdict(results)
	return &FeatureResult{
		Name:    name,
		Enabled: verdict > 0,
		Verdict: verdict,
		Trace:   trace,
	}, nil
}
