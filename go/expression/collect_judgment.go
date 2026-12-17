//ff:func feature=expression type=util control=sequence
//ff:what CollectJudgment — 지정한 그래프를 측정 맥락에서 추적 평가하고 결과와 오류를 수집 함수에 전달한다
package expression

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// CollectJudgment evaluates one named graph on its own ground. The collector
// receives the caller's scope, graph name, ground, ordered results and error.
// Returning nil from the collector continues the workflow after a diagnostic.
// Do not read an older successful judgment when this evaluation failed.
func CollectJudgment(ctx toulmin.Context, backing toulmin.Backing) error {
	name, err := toulmin.Arg[string](ctx, backing, "name")
	if err != nil {
		return err
	}
	graphs, err := toulmin.Arg[map[string]*toulmin.Graph](ctx, backing, "graphs")
	if err != nil {
		return err
	}
	graph := graphs[name]
	if graph == nil {
		return fmt.Errorf("CollectJudgment: unknown graph %q", name)
	}
	ground, err := toulmin.Arg[toulmin.Context](ctx, backing, "ground")
	if err != nil {
		return err
	}
	collect, err := toulmin.Arg[func(toulmin.Context, string, toulmin.Context, []toulmin.EvalResult, error) error](ctx, backing, "collect")
	if err != nil {
		return err
	}
	if collect == nil {
		return fmt.Errorf("CollectJudgment: nil collector")
	}
	v, evidence, trace, evalErr := graph.EvaluateTrace(ground)
	var results []toulmin.EvalResult
	if evalErr == nil && len(trace) > 0 && trace[0].Activated {
		results = []toulmin.EvalResult{{Name: trace[0].Name, Verdict: v, Evidence: evidence, Trace: trace}}
	}
	return collect(ctx, name, ground, results, evalErr)
}
