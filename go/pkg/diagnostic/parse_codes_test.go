//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what ParseCodes — 바른 codes.yaml은 수준·기본 이름을 채워 읽고, 빈 입력은 빈 목록, 문법·모르는 키·항목 오류는 오류
package diagnostic

import (
	"reflect"
	"strings"
	"testing"
)

func TestParseCodes(t *testing.T) {
	good := `
- code: FTP-001
  name: CodeRead
  summary: file cannot be read
  legacy: FT-READ
  explain: |
    The file is missing.
  example:
    bad: "x"
    good: "y"
  fix: Create it.
- code: FTV-001
  summary: op is unique
- code: FTL-001
  retired: true
`
	infos, err := ParseCodes([]byte(good))
	want := []CodeInfo{
		{Code: "FTP-001", Name: "CodeRead", Level: LevelCheck, Summary: "file cannot be read", Legacy: "FT-READ", Explain: "The file is missing.\n", Example: Example{Bad: "x", Good: "y"}, Fix: "Create it."},
		{Code: "FTV-001", Name: "CodeFTV001", Level: LevelCheck, Summary: "op is unique"},
		{Code: "FTL-001", Level: LevelLint, Retired: true},
	}
	if err != nil || !reflect.DeepEqual(infos, want) {
		t.Fatalf("good: %v\n%#v", err, infos)
	}
	if infos, err := ParseCodes(nil); err != nil || infos != nil {
		t.Errorf("empty: %v %v", infos, err)
	}
	for _, c := range []struct{ src, want string }{
		{"- code: [", "codes.yaml: yaml:"},
		{"- code: FTP-001\n  summary: s\n  level: check\n", "field level not found"},
		{"- code: FTP-1\n  summary: s\n", `codes.yaml: "FTP-1" is not`},
	} {
		if _, err := ParseCodes([]byte(c.src)); err == nil || !strings.Contains(err.Error(), c.want) {
			t.Errorf("%q: got %v, want %q", c.src, err, c.want)
		}
	}
}
