//ff:func feature=response type=util control=sequence
//ff:what TestContentTypeOf — 확장자로 아는 타입, 모르면 octet-stream
package response

import (
	"strings"
	"testing"
)

func TestContentTypeOf(t *testing.T) {
	if got := contentTypeOf("a.json"); !strings.HasPrefix(got, "application/json") {
		t.Errorf("json: got %q", got)
	}
	if got := contentTypeOf("noext"); got != "application/octet-stream" {
		t.Errorf("noext: got %q", got)
	}
}
