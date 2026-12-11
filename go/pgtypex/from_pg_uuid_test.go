//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgUUID — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
	"github.com/oapi-codegen/runtime/types"
)

func TestFromPgUUID(t *testing.T) {
	v := types.UUID{0x01, 0x02}
	if got := FromPgUUID(pgtype.UUID{Bytes: v, Valid: true}); got != v {
		t.Fatalf("FromPgUUID=%v, want %v", got, v)
	}
}
