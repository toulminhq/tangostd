//ff:func feature=diagnostic type=util control=sequence
//ff:what Exercise explicit case identity, ordered evidence and atomic failure
package diagnostic

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFromJudgment(t *testing.T) {
	ctx := toulmin.NewContext()
	var out []map[string]string
	catalog := map[string]map[string]string{"X": {"severity": "WARNING", "message": "{{.Item.name}} {{.Evidence.Actual}}"}}
	items := []map[string]any{{"name": "a"}, {"name": "b"}, {"name": "c"}}
	witness := toulmin.EvalResult{Verdict: 1, Evidence: toulmin.Fact{Actual: 7}}
	nested := []toulmin.EvalResult{witness}
	positive := toulmin.EvalResult{Name: "opaque", Verdict: 1, Evidence: nested}
	rows := []toulmin.EvalResult{{Verdict: 1, Evidence: []toulmin.EvalResult{positive, {Verdict: -1}, positive}}}
	record := map[string]any{"verdict": 1.0, "results": rows}
	b := toulmin.Backing{toulmin.InSpec{Name: "code", Value: "X"}, toulmin.InSpec{Name: "catalog", Value: catalog}, toulmin.InSpec{Name: "findings", Value: &out}, toulmin.InSpec{Name: "result", Value: record}, toulmin.InSpec{Name: "items", Value: items}}
	if err := FromJudgment(ctx, b); err != nil || len(out) != 2 || out[0]["message"] != "a 7" || out[1]["message"] != "c 7" {
		t.Fatal(err, out)
	}
	delete(items[2], "name")
	if err := FromJudgment(ctx, b); err == nil || len(out) != 2 {
		t.Fatal(err, out)
	}
	rows[0].Evidence = []toulmin.EvalResult{positive}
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
	record["results"] = []toulmin.EvalResult{witness, witness}
	if err := FromJudgment(ctx, b[:4]); err == nil || len(out) != 3 {
		t.Fatal("multiple conclusions accepted")
	}
}
