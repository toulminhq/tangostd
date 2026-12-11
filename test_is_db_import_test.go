//ff:func feature=rules type=rule control=iteration dimension=1
//ff:what isDBImport — import 경로가 SQL DB 접근 패키지인지 (database/sql·pgx·lib/pq, pgx/v5/pgtype 은 값 변환이라 허용)
package tangostd

import "strings"

// allowedPgtype is the pgx value-conversion subtree (pgtypex uses it); it
// opens no connection, so it is not DB access.
const allowedPgtype = "github.com/jackc/pgx/v5/pgtype"

// isDBImport reports whether an import path is a SQL database access
// package: database/sql (and below), all of github.com/jackc/pgx except the
// pgx/v5/pgtype subtree, and github.com/lib/pq. Prefixes match on whole path
// segments.
func isDBImport(path string) bool {
	if path == allowedPgtype || strings.HasPrefix(path, allowedPgtype+"/") {
		return false
	}
	for _, p := range []string{"database/sql", "github.com/jackc/pgx", "github.com/lib/pq"} {
		if path == p || strings.HasPrefix(path, p+"/") {
			return true
		}
	}
	return false
}
