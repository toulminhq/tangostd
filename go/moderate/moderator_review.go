//ff:func feature=moderate type=engine control=sequence
//ff:what Review: 콘텐츠 모더레이션 판정
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Review evaluates the content and returns a ReviewResult.
// verdict > 0.3 → allow, 0 < verdict <= 0.3 → flag, verdict <= 0 → block.
func (m *Moderator) Review(content *Content, cctx *ContentContext) (*ReviewResult, error) {
	ctx := buildModerateContext(content, cctx)
	results, err := m.graph.Evaluate(ctx, toulmin.EvalOption{Trace: true})
	if err != nil {
		return nil, err
	}
	v, trace := reviewVerdict(results)
	var action Action
	switch {
	case v > 0.3:
		action = ActionAllow
	case v > 0:
		action = ActionFlag
	default:
		action = ActionBlock
	}
	return &ReviewResult{
		Allowed: action == ActionAllow,
		Verdict: v,
		Action:  action,
		Trace:   trace,
	}, nil
}
