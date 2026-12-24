//ff:func feature=diagnostic type=test control=sequence
//ff:what MustParseCodes — 바른 입력은 목록, 틀린 입력은 panic
package diagnostic

import "testing"

func TestMustParseCodes(t *testing.T) {
	if infos := MustParseCodes([]byte("- code: HUP-001\n  summary: s\n")); len(infos) != 1 || infos[0].Name != "CodeHUP001" {
		t.Errorf("got %v", infos)
	}
	defer func() {
		if recover() == nil {
			t.Error("no panic on a bad codes.yaml")
		}
	}()
	MustParseCodes([]byte("- code: nope\n"))
}
