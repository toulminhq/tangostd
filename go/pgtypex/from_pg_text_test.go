//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgText — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgText(t *testing.T) {
	v := "hello"
	if got := FromPgText(pgtype.Text{String: v, Valid: true}); got != v {
		t.Fatalf("FromPgText=%v, want %v", got, v)
	}
}
