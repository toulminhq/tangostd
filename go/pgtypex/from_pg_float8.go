//ff:func feature=pgtypex type=util control=sequence
//ff:what NOT NULL pgtype.Float8 을 float64 로 unwrap 한다
package pgtypex

import "github.com/jackc/pgx/v5/pgtype"

func FromPgFloat8(v pgtype.Float8) float64 {
	return v.Float64
}
