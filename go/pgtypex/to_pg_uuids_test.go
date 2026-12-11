//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgUUIDs — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"

	"github.com/oapi-codegen/runtime/types"
)

func TestToPgUUIDs(t *testing.T) {
	src := []types.UUID{types.UUID{0x01, 0x02}, types.UUID{0x03}}
	out := ToPgUUIDs(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].Bytes != src[0] || out[1].Bytes != src[1] {
		t.Fatalf("ToPgUUIDs: %+v", out)
	}
	if ToPgUUIDs(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
