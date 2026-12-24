//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what CodeLevel — P·V는 check, L은 lint, tangdown 코드 TGP/TGV/TGL-NNN도 같은 꼴, 교차 코드 네 글자+V·L, 번호 없는 TGP·교차 P·C 등 형식이 틀리면 false
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

func TestCodeLevel(t *testing.T) {
	cases := []struct {
		code  string
		level diagnostic.Level
		ok    bool
	}{
		{"FTP-001", diagnostic.LevelCheck, true},
		{"MFV-012", diagnostic.LevelCheck, true},
		{"CSL-001", diagnostic.LevelLint, true},
		{"TGP-020", diagnostic.LevelCheck, true},
		{"TGV-030", diagnostic.LevelCheck, true},
		{"TGL-005", diagnostic.LevelLint, true},
		{"TGP", "", false},
		{"TGV", "", false},
		{"TGL", "", false},
		{"YGP", "", false},
		{"YGC-001", diagnostic.LevelCheck, true},
		{"YGC", "", false},
		{"FTC-001", "", false},
		{"FT-01", "", false},
		{"MF-P01", "", false},
		{"HU-SYNTAX", "", false},
		{"FTX-001", "", false},
		{"FTP-01", "", false},
		{"FTP-0001", "", false},
		{"ftp-001", "", false},
		{"FTP-001 ", "", false},
		{"FTOAV-001", diagnostic.LevelCheck, true},
		{"CSSTL-002", diagnostic.LevelLint, true},
		{"FTOAP-001", "", false},
		{"FTOAC-001", "", false},
		{"YGTGC-001", "", false},
		{"FTOV-001", "", false},
		{"FTOAXV-001", "", false},
		{"FTOAV-01", "", false},
		{"ftoaV-001", "", false},
		{"", "", false},
	}
	for _, c := range cases {
		level, ok := diagnostic.CodeLevel(c.code)
		if level != c.level || ok != c.ok {
			t.Errorf("CodeLevel(%q) = %q, %v; want %q, %v", c.code, level, ok, c.level, c.ok)
		}
	}
}
