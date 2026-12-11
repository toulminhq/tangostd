//ff:func feature=rules type=util control=iteration dimension=1
//ff:what dbImportChain — 패키지에서 저장소 안 패키지를 거쳐 SQL DB 접근 패키지에 닿는 import 경로를 찾는다
package tangostd

// dbImportChain returns the import chain from pkg to the first SQL DB access
// package it reaches, directly or through other in-repo packages (keys of
// imports), e.g. [a, b, database/sql]. It returns nil when there is none.
// seen guards against revisiting a package.
func dbImportChain(pkg string, imports map[string][]string, seen map[string]bool) []string {
	if seen[pkg] {
		return nil
	}
	seen[pkg] = true
	for _, imp := range imports[pkg] {
		if isDBImport(imp) {
			return []string{pkg, imp}
		}
		if _, inRepo := imports[imp]; !inRepo {
			continue
		}
		if chain := dbImportChain(imp, imports, seen); chain != nil {
			return append([]string{pkg}, chain...)
		}
	}
	return nil
}
