//ff:func feature=approve type=engine control=iteration dimension=1
//ff:what stepVerdict — 활성 판정의 최솟값과 전체 추적을 반환하고 빈 단계는 거절한다
package approve

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func stepVerdict(results []toulmin.EvalResult) (float64, []toulmin.TraceEntry) {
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
