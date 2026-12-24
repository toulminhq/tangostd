//ff:func feature=diagnostic type=util control=sequence
//ff:what Exercise explicit case identity, ordered evidence and atomic failure
package diagnostic

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestFromJudgment(t *testing.T) {
	ctx := tangine.NewContext()
	var out []map[string]string
	catalog := map[string]map[string]string{"X": {"severity": "WARNING", "message": "{{.Item.name}} {{.Evidence.Actual}}"}}
	items := []map[string]any{{"name": "a"}, {"name": "b"}, {"name": "c"}}
	witness := tangine.EvalResult{Verdict: 1, Evidence: tangine.Fact{Actual: 7}}
	nested := []tangine.EvalResult{witness}
	positive := tangine.EvalResult{Name: "opaque", Verdict: 1, Evidence: nested}
	rows := []tangine.EvalResult{{Verdict: 1, Evidence: []tangine.EvalResult{positive, {Verdict: -1}, positive}}}
	record := map[string]any{"verdict": 1.0, "results": rows}
	b := tangine.Backing{tangine.InSpec{Name: "code", Value: "X"}, tangine.InSpec{Name: "catalog", Value: catalog}, tangine.InSpec{Name: "findings", Value: &out}, tangine.InSpec{Name: "result", Value: record}, tangine.InSpec{Name: "items", Value: items}}
	if err := FromJudgment(ctx, b); err != nil || len(out) != 2 || out[0]["message"] != "a 7" || out[1]["message"] != "c 7" {
		t.Fatal(err, out)
	}
	delete(items[2], "name")
	if err := FromJudgment(ctx, b); err == nil || len(out) != 2 {
		t.Fatal(err, out)
	}
	rows[0].Evidence = []tangine.EvalResult{positive}
	if err := FromJudgment(ctx, b); err == nil {
		t.Fatal("missing evidence was accepted")
	}
	record["verdict"] = -1.0
	if err := FromJudgment(ctx, b); err != nil || len(out) != 2 {
		t.Fatal(err, out)
	}
	record["verdict"] = 1.0
	record["results"] = nested
	catalog["X"]["message"] = "{{.Code}} {{.Evidence.Actual}}"
	if err := FromJudgment(ctx, b[:4]); err != nil || len(out) != 3 || out[2]["message"] != "X 7" {
		t.Fatal(err, out)
	}
	record["results"] = []tangine.EvalResult{witness, witness}
	if err := FromJudgment(ctx, b[:4]); err == nil || len(out) != 3 {
		t.Fatal("multiple conclusions accepted")
	}
}
