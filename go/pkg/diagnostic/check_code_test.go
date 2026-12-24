//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what CheckCode — 형식과 글자↔수준이 맞으면 nil, 형식 오류·수준 불일치면 오류
package diagnostic_test

import (
	"strings"
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

func TestCheckCode(t *testing.T) {
	cases := []struct {
		code  string
		level diagnostic.Level
		err   string // "" when CheckCode must pass
	}{
		{"FTP-001", diagnostic.LevelCheck, ""},
		{"OAV-003", diagnostic.LevelCheck, ""},
		{"CSL-001", diagnostic.LevelLint, ""},
		{"TGL-005", diagnostic.LevelLint, ""},
		{"FTL-001", diagnostic.LevelCheck, `"FTL-001" needs level lint`},
		{"STV-010", diagnostic.LevelLint, `"STV-010" needs level check`},
		{"TGP-020", diagnostic.LevelLint, `"TGP-020" needs level check`},
		{"TGP", diagnostic.LevelCheck, `"TGP" is not`},
		{"HU-SYNTAX", diagnostic.LevelCheck, `"HU-SYNTAX" is not`},
		{"FT-01", diagnostic.LevelCheck, `"FT-01" is not`},
		{"FTOAV-001", diagnostic.LevelCheck, ""},
		{"CSSTL-002", diagnostic.LevelLint, ""},
		{"FTOAL-001", diagnostic.LevelCheck, `"FTOAL-001" needs level lint`},
		{"FTOAP-001", diagnostic.LevelCheck, `"FTOAP-001" is not`},
	}
	for _, c := range cases {
		err := diagnostic.CheckCode(c.code, c.level)
		if c.err == "" && err != nil {
			t.Errorf("CheckCode(%q, %q) = %v, want nil", c.code, c.level, err)
		}
		if c.err != "" && (err == nil || !strings.Contains(err.Error(), c.err)) {
			t.Errorf("CheckCode(%q, %q) = %v, want error containing %s", c.code, c.level, err, c.err)
		}
	}
}
