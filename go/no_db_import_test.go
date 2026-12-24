//ff:func feature=rules type=rule control=iteration dimension=1
//ff:what TestNoDBImport — 어떤 패키지도(시험 파일 제외) 직접 또는 저장소 안 패키지를 거쳐 SQL DB 접근 패키지를 import 하지 않는다
package tangstd

import (
	"slices"
	"strings"
	"testing"
)

// TestNoDBImport enforces the README rule "tangstd does not access a
// database": no non-test file of any package imports database/sql, pgx
// (except the pgx/v5/pgtype value types) or lib/pq, directly or through
// another in-repo package. DB access belongs to yongol models called by
// TANGDOWN documents.
func TestNoDBImport(t *testing.T) {
	cases := map[string]bool{
		"database/sql":                            true,
		"database/sql/driver":                     true,
		"github.com/jackc/pgx/v5":                 true,
		"github.com/jackc/pgx/v5/pgxpool":         true,
		"github.com/jackc/pgx/v4":                 true,
		"github.com/lib/pq":                       true,
		"github.com/jackc/pgx/v5/pgtype":          false,
		"github.com/jackc/pgx/v5/pgtype/zeronull": false,
		"github.com/jackc/pgxlisten":              false,
		"database/sqlx":                           false,
		"encoding/json":                           false,
	}
	for p, want := range cases {
		if got := isDBImport(p); got != want {
			t.Errorf("isDBImport(%q) = %v, want %v", p, got, want)
		}
	}

	imports := repoImports(t, modulePath(t))
	if imports[modulePath(t)+"/pkg/expression"] == nil {
		t.Fatalf("found only %d packages; the walk is broken", len(imports))
	}
	pkgs := make([]string, 0, len(imports))
	for p := range imports {
		pkgs = append(pkgs, p)
	}
	slices.Sort(pkgs)
	for _, p := range pkgs {
		if chain := dbImportChain(p, imports, map[string]bool{}); chain != nil {
			t.Errorf("DB access import: %s", strings.Join(chain, " → "))
		}
	}
}
