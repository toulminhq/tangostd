//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgFloat4Ptr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgFloat4Ptr(t *testing.T) {
	if FromPgFloat4Ptr(pgtype.Float4{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := float32(-2.25)
	got := FromPgFloat4Ptr(pgtype.Float4{Float32: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgFloat4Ptr=%v", got)
	}
}
