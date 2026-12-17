//ff:func feature=diagnostic type=util control=sequence
//ff:what Check real All and Any records including vacuous truth and literal summaries
package diagnostic

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestQuantified(t *testing.T) {
	ctx := toulmin.NewContext()
	var out []map[string]string
	catalog := map[string]map[string]string{"X": {"severity": "WARNING", "summary": "literal {{name}}"}}
	rule := func(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
		raw, _ := ctx.Get("row")
		return raw.(map[string]any)["score"].(float64), nil
	}
	all := toulmin.NewGraph("all")
	all.Rule(rule).All("list", "row")
	anyGraph := toulmin.NewGraph("any")
	anyGraph.Rule(rule).Any("list", "row")
	emit := func(name string, g *toulmin.Graph, items []map[string]any) error {
		ctx.Set("list", items)
		if _, _, err := g.Evaluate(ctx); err != nil {
			return err
		}
		return FromJudgment(ctx, toulmin.Backing{
			toulmin.InSpec{Name: "code", Value: "X"}, toulmin.InSpec{Name: "catalog", Value: catalog},
			toulmin.InSpec{Name: "findings", Value: &out}, toulmin.InSpec{Name: "items", Path: []string{"list"}},
			toulmin.InSpec{Name: "result", Value: toulmin.CtxRef{Path: []string{"judgments", name}}},
		})
	}
	if err := emit("all", all, nil); err != nil || len(out) != 0 {
		t.Fatal(err, out)
	}
	items := []map[string]any{{"score": 1.0, "subject": "a"}, {"score": -1.0, "subject": "b"}}
	if err := emit("all", all, items); err != nil || len(out) != 0 {
		t.Fatal(err, out)
	}
	if err := emit("any", anyGraph, items); err != nil || len(out) != 1 || out[0]["subject"] != "a" || out[0]["message"] != "literal {{name}}" {
		t.Fatal(err, out)
	}
	items[1]["score"] = 1.0
	if err := emit("all", all, items); err != nil || len(out) != 3 || out[2]["subject"] != "b" {
		t.Fatal(err, out)
	}
}
