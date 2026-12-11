//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgFloat4 — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgFloat4(t *testing.T) {
	v := float32(1.5)
	if got := FromPgFloat4(pgtype.Float4{Float32: v, Valid: true}); got != v {
		t.Fatalf("FromPgFloat4=%v, want %v", got, v)
	}
}
