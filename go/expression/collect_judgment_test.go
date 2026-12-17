//ff:func feature=expression type=util control=sequence
//ff:what TestCollectJudgment — 판정 원문과 추적, 오류 수집 후 계속 실행과 중단을 확인한다
package expression

import (
	"errors"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestCollectJudgment(t *testing.T) {
	ctx, ground := toulmin.NewContext(), toulmin.NewContext()
	good, bad := toulmin.NewGraph("ok"), toulmin.NewGraph("bad")
	good.Rule(func(c toulmin.Context, _ toulmin.Backing) (float64, any) { v, _ := c.Get("x"); return 1, v })
	bad.Rule(func(toulmin.Context, toulmin.Backing) (float64, any) { panic("broken") })
	ground.Set("x", 42)
	stop := errors.New("stop")
	var calls []string
	collect := func(scope toulmin.Context, name string, facts toulmin.Context, rows []toulmin.EvalResult, err error) error {
		calls = append(calls, name)
		if name == "bad" && err != nil {
			return nil
		}
		if scope != ctx || facts != ground || err != nil || len(rows) != 1 || rows[0].Evidence != 42 || len(rows[0].Trace) == 0 {
			t.Fatal(name, rows, err)
		}
		return stop
	}
	b := toulmin.Backing{toulmin.InSpec{Name: "name", Path: []string{"case"}}, toulmin.InSpec{Name: "graphs", Value: map[string]*toulmin.Graph{"ok": good, "bad": bad}}, toulmin.InSpec{Name: "ground", Value: ground}, toulmin.InSpec{Name: "collect", Value: collect}}
	ctx.Set("case", "bad")
	if err := CollectJudgment(ctx, b); err != nil {
		t.Fatal(err)
	}
	ctx.Set("case", "ok")
	if err := CollectJudgment(ctx, b); !errors.Is(err, stop) || len(calls) != 2 {
		t.Fatal(calls, err)
	}
	if _, ok := ground.Get("judgments"); !ok {
		t.Fatal("missing judgment")
	}
	inactive := toulmin.NewGraph("inactive")
	inactive.Rule(func(toulmin.Context, toulmin.Backing) (float64, any) { return -1, 42 })
	b[1] = toulmin.InSpec{Name: "graphs", Value: map[string]*toulmin.Graph{"inactive": inactive}}
	ctx.Set("case", "inactive")
	if err := CollectJudgment(ctx, b); !errors.Is(err, stop) {
		t.Fatal(err)
	}
	ctx.Set("case", "missing")
	if err := CollectJudgment(ctx, b); err == nil {
		t.Fatal("missing graph accepted")
	}
}
