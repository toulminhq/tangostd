//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what completeCode — 형식·중복 코드·은퇴·기본 이름·이름 형식·중복 이름·요약 한 줄 검사의 모든 갈래
package diagnostic

import (
	"strings"
	"testing"
)

func TestCompleteCode(t *testing.T) {
	cases := []struct {
		in       CodeInfo
		wantErr  string
		wantName string
		level    Level
	}{
		{CodeInfo{Code: "bad"}, "is not", "", ""},
		{CodeInfo{Code: "MFV-001", Summary: "s"}, "listed twice", "", LevelCheck},
		{CodeInfo{Code: "MFL-009", Retired: true}, "", "", LevelLint},
		{CodeInfo{Code: "MFV-002", Summary: "s"}, "", "CodeMFV002", LevelCheck},
		{CodeInfo{Code: "MFV-003", Name: "lower", Summary: "s"}, "not an exported Go identifier", "lower", LevelCheck},
		{CodeInfo{Code: "MFV-004", Name: "Code 1", Summary: "s"}, "not an exported Go identifier", "Code 1", LevelCheck},
		{CodeInfo{Code: "MFV-005", Name: "CodeTaken", Summary: "s"}, "used twice", "CodeTaken", LevelCheck},
		{CodeInfo{Code: "MFV-006"}, "summary must be", "CodeMFV006", LevelCheck},
		{CodeInfo{Code: "MFV-007", Summary: "a\nb"}, "summary must be", "CodeMFV007", LevelCheck},
		{CodeInfo{Code: "MFV-008", Name: "CodeEight", Summary: "s"}, "", "CodeEight", LevelCheck},
		{CodeInfo{Code: "FTOAL-001", Summary: "s"}, "", "CodeFTOAL001", LevelLint},
		{CodeInfo{Code: "FTOAP-001", Summary: "s"}, "is not", "", ""},
	}
	codes := map[string]bool{"MFV-001": true}
	names := map[string]bool{"CodeTaken": true}
	for _, c := range cases {
		in := c.in
		err := completeCode(&in, codes, names)
		if c.wantErr == "" && err != nil || c.wantErr != "" && (err == nil || !strings.Contains(err.Error(), c.wantErr)) {
			t.Errorf("%s: err %v, want %q", c.in.Code, err, c.wantErr)
		}
		if in.Name != c.wantName || in.Level != c.level {
			t.Errorf("%s: name %q level %q, want %q %q", c.in.Code, in.Name, in.Level, c.wantName, c.level)
		}
	}
	if !codes["MFL-009"] || !names["CodeEight"] || !names["CodeMFV006"] {
		t.Errorf("recorded codes %v names %v", codes, names)
	}
}
