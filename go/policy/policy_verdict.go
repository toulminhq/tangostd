//ff:func feature=policy type=engine control=iteration dimension=1
//ff:what policyVerdict — 활성 판정의 최솟값과 전체 추적을 반환하고 결과가 없으면 -1로 판정한다
package policy

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func policyVerdict(results []toulmin.EvalResult) (float64, []toulmin.TraceEntry) {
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
