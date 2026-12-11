//ff:func feature=auth type=util control=sequence
//ff:what TestDecodeJSONNumber — 큰 정수를 json.Number 로 보존하고, 잘못된 JSON 은 오류
package auth

import (
	"encoding/json"
	"testing"
)

func TestDecodeJSONNumber(t *testing.T) {
	var m map[string]any
	if err := decodeJSONNumber([]byte(`{"id":9007199254740993}`), &m); err != nil || m["id"] != json.Number("9007199254740993") {
		t.Fatalf("got %#v, %v", m, err)
	}
	if err := decodeJSONNumber([]byte(`nope`), &m); err == nil {
		t.Fatal("want error")
	}
}
