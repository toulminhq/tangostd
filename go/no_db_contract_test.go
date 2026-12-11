//ff:func feature=rules type=rule control=iteration dimension=1
//ff:what TestNoDBContract — 어떤 interface.yaml 도 SQL 포트·canonical DDL/쿼리·SQL 문·postgres 구현 계약을 두지 않는다 (DB 를 감싼 주입 저장소 금지)
package tangostd

import (
	"io/fs"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

// TestNoDBContract enforces the README rule "tangostd does not take a store
// that wraps a database": a package's interface.yaml is where a store
// injected through Init used to be declared as SQL (query ports, canonical
// DDL / queries, postgres-gated ports). None may remain; file, session,
// cache and queue backends are not databases.
func TestNoDBContract(t *testing.T) {
	violating := "ports:\n  - name: X\n    when: manifest.cache.backend == \"postgres\"\n    query:\n      cardinality: one\n" +
		"canonical_ddl: |\n  CREATE TABLE t (k TEXT);\ncanonical_queries: |\n  SELECT v FROM t WHERE k = @k;\n"
	if got := dbContractReasons(violating); len(got) != 5 {
		t.Fatalf("detector must flag all five signs, got %v", got)
	}
	if got := dbContractReasons("version: 1\npackage: p\ndescription: \"DB-free\"\nports: []\n"); got != nil {
		t.Fatalf("clean file flagged: %v", got)
	}

	var files []string
	err := filepath.WalkDir(".", func(p string, d fs.DirEntry, err error) error {
		if err != nil {
			return err
		}
		if d.IsDir() && p != "." && strings.HasPrefix(d.Name(), ".") {
			return filepath.SkipDir
		}
		if d.Name() == "interface.yaml" {
			files = append(files, p)
		}
		return nil
	})
	if err != nil {
		t.Fatal(err)
	}
	if len(files) == 0 {
		t.Fatal("no interface.yaml found; the walk is broken")
	}
	for _, f := range files {
		data, err := os.ReadFile(f)
		if err != nil {
			t.Fatal(err)
		}
		if reasons := dbContractReasons(string(data)); reasons != nil {
			t.Errorf("%s: DB contract: %s", f, strings.Join(reasons, ", "))
		}
	}
}
