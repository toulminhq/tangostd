//ff:func feature=auth type=util control=sequence
//ff:what TestPlainNumbers — 정수 json.Number 는 int64, 소수·범위 밖은 float64, 맵·배열 안까지, 나머지는 그대로
package auth

import (
	"encoding/json"
	"reflect"
	"testing"
)

func TestPlainNumbers(t *testing.T) {
	in := map[string]any{
		"id":   json.Number("9007199254740993"),
		"f":    json.Number("1.5"),
		"big":  json.Number("1e30"),
		"list": []any{json.Number("2"), "s"},
		"s":    "x",
	}
	want := map[string]any{
		"id":   int64(9007199254740993),
		"f":    1.5,
		"big":  1e30,
		"list": []any{int64(2), "s"},
		"s":    "x",
	}
	if got := plainNumbers(in); !reflect.DeepEqual(got, want) {
		t.Fatalf("got %#v", got)
	}
}
