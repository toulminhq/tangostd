//ff:func feature=diagnostic type=test control=sequence
//ff:what GenerateCodes — 살아 있는 코드만 gofmt된 상수로(은퇴 제외, 주석=요약), 이름이 틀리면 원문 그대로
package diagnostic

import (
	"strings"
	"testing"
)

func TestGenerateCodes(t *testing.T) {
	got := string(GenerateCodes("features", []CodeInfo{
		{Code: "FTP-001", Name: "CodeRead", Summary: "file cannot be read"},
		{Code: "FTV-001", Retired: true},
		{Code: "FTV-002", Name: "CodeFTV002", Summary: "op is unique"},
	}))
	want := `// Code generated from codes.yaml by diagnostic.GenerateCodes. DO NOT EDIT.

package features

// Diagnostic codes, generated from codes.yaml: the single source of each
// code's summary, legacy names, explanation and examples (yongl <ssot> codes,
// yongl explain <code>). The level follows the kind letter (CodeLevel).
const (
	CodeRead   = "FTP-001" // file cannot be read
	CodeFTV002 = "FTV-002" // op is unique
)
`
	if got != want {
		t.Errorf("got\n%s\nwant\n%s", got, want)
	}
	raw := string(GenerateCodes("p", []CodeInfo{{Code: "FTP-001", Name: "1bad", Summary: "s"}}))
	if !strings.Contains(raw, "\t1bad = \"FTP-001\" // s\n") {
		t.Errorf("unformattable source not returned raw:\n%s", raw)
	}
}
