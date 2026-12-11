//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgBool — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgBool(t *testing.T) {
	v := true
	if got := FromPgBool(pgtype.Bool{Bool: v, Valid: true}); got != v {
		t.Fatalf("FromPgBool=%v, want %v", got, v)
	}
}
