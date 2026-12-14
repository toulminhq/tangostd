//ff:func feature=rules type=engine control=sequence
//ff:what TestActiveVerdict — 두 번째 활성 판정이 반박되면 일반·추적 평가가 모두 거부하는지 확인
package tangostd

import (
	"net/http"
	"net/http/httptest"
	"testing"

	"github.com/toulminhq/tangostd/go/feature"
	"github.com/toulminhq/tangostd/go/moderate"
	"github.com/toulminhq/tangostd/go/policy"
	"github.com/toulminhq/tangostd/go/state"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestActiveVerdict(t *testing.T) {
	graph := toulmin.NewGraph("two")
	graph.Rule(func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil })
	disputed := graph.Rule(func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil })
	graph.Counter(func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil }).Attacks(disputed)

	request := func(*http.Request) *policy.RequestContext { return &policy.RequestContext{} }
	next := http.HandlerFunc(func(http.ResponseWriter, *http.Request) { t.Error("allowed a disputed policy") })
	checkGuard := func(handler http.Handler) {
		w := httptest.NewRecorder()
		handler.ServeHTTP(w, httptest.NewRequest("GET", "/", nil))
		if w.Code != http.StatusForbidden {
			t.Errorf("policy response %d", w.Code)
		}
	}
	checkGuard(policy.Guard(graph, request)(next))
	checkGuard(policy.GuardDebug(graph, request)(next))

	flags := feature.NewFlags()
	flags.Register("x", graph)
	enabled, err := flags.IsEnabled("x", &feature.UserContext{})
	if err != nil || enabled {
		t.Errorf("flag enabled=%v err=%v", enabled, err)
	}
	f, err := flags.EvaluateTrace("x", &feature.UserContext{})
	if err != nil || f.Enabled || f.Verdict != 0 || len(f.Trace) < 3 {
		t.Errorf("feature %+v err=%v", f, err)
	}

	machine := state.NewMachine()
	machine.Add("a", "go", "b", graph)
	req := &state.TransitionRequest{From: "a", To: "b", Event: "go"}
	v, err := machine.Can(req, &state.TransitionContext{})
	if err != nil || v != 0 {
		t.Errorf("state %v err=%v", v, err)
	}
	tr, err := machine.CanTrace(req, &state.TransitionContext{})
	if err != nil || tr.Verdict != 0 || len(tr.Trace) < 3 {
		t.Errorf("state %+v err=%v", tr, err)
	}

	review, err := moderate.NewModerator(graph).Review(&moderate.Content{}, &moderate.ContentContext{})
	if err != nil || review.Action != moderate.ActionBlock || review.Verdict != 0 || len(review.Trace) < 3 {
		t.Errorf("review %+v err=%v", review, err)
	}
}
