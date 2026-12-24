//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what CheckCodeUse — 여러 폴더의 손으로 쓴 파일에서 쓰인 상수는 통과, 안 쓰인 살아 있는 상수·코드 리터럴·못 읽는 폴더는 오류, 은퇴 코드는 무시
package diagnostic

import (
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func TestCheckCodeUse(t *testing.T) {
	a, b := t.TempDir(), t.TempDir()
	write := func(dir, name, src string) {
		if err := os.WriteFile(filepath.Join(dir, name), []byte(src), 0o644); err != nil {
			t.Fatal(err)
		}
	}
	write(a, "a.go", "package p\n\nvar _ = CodeA\nvar _ = \"FTV-009\"\n")
	write(a, "a_test.go", "package p\n\nvar _ = CodeB\n")
	write(b, "b.go", "package q\n\nvar _ = CodeD\n")
	infos := []CodeInfo{
		{Code: "FTV-001", Name: "CodeA"},
		{Code: "FTV-002", Name: "CodeB"},
		{Code: "FTV-003", Name: "CodeC", Retired: true},
		{Code: "FTV-004", Name: "CodeD"},
	}
	errs := CheckCodeUse(infos, a, b, filepath.Join(a, "missing"))
	var got []string
	for _, err := range errs {
		got = append(got, err.Error())
	}
	text := strings.Join(got, "\n")
	if len(errs) != 3 || !strings.Contains(text, `code literal "FTV-009"`) || !strings.Contains(text, "CodeB (FTV-002) is live") || !strings.Contains(text, "missing") {
		t.Errorf("got %d errors:\n%s", len(errs), text)
	}
	if errs := CheckCodeUse(infos[:1], a); len(errs) != 1 {
		t.Errorf("only the literal expected: %v", errs)
	}
}
