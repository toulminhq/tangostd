//ff:func feature=state type=engine control=iteration dimension=1
//ff:what transitionVerdict — 활성 판정의 최솟값과 전체 추적을 반환하고 결과가 없으면 -1로 판정한다
package state

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func transitionVerdict(results []toulmin.EvalResult) (float64, []toulmin.TraceEntry) {
	if len(results) == 0 {
		return -1, nil
	}
	verdict := results[0].Verdict
	var trace []toulmin.TraceEntry
	for _, r := range results {
		verdict = min(verdict, r.Verdict)
		trace = append(trace, r.Trace...)
	}
	return verdict, trace
}
