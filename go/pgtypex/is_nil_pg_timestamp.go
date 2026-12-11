//ff:func feature=pgtypex type=util control=sequence
//ff:what pgtype.Timestamp 가 SQL NULL 인지 검사한다
package pgtypex

import "github.com/jackc/pgx/v5/pgtype"

func IsNilPgTimestamp(v pgtype.Timestamp) bool {
	return !v.Valid
}
