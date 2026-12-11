//ff:func feature=pgtypex type=util control=sequence
//ff:what TestUUIDToString — canonical 8-4-4-4-12 hex, NULL 은 빈 문자열
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestUUIDToString(t *testing.T) {
	pg := pgtype.UUID{Bytes: [16]byte{0x55, 0x0e, 0x84, 0x00, 0xe2, 0x9b, 0x41, 0xd4, 0xa7, 0x16, 0x44, 0x66, 0x55, 0x44, 0x00, 0x00}, Valid: true}
	if got := UUIDToString(pg); got != "550e8400-e29b-41d4-a716-446655440000" {
		t.Fatalf("UUIDToString=%q", got)
	}
	if got := UUIDToString(pgtype.UUID{}); got != "" {
		t.Errorf("NULL must render as empty: got %q", got)
	}
}
