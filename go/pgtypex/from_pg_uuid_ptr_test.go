//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgUUIDPtr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
	"github.com/oapi-codegen/runtime/types"
)

func TestFromPgUUIDPtr(t *testing.T) {
	if FromPgUUIDPtr(pgtype.UUID{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := types.UUID{0x03}
	got := FromPgUUIDPtr(pgtype.UUID{Bytes: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgUUIDPtr=%v", got)
	}
}
