//ff:func feature=rules type=rule control=iteration dimension=1
//ff:what dbContractReasons — interface.yaml 내용에서 DB 계약(SQL 포트·canonical DDL/쿼리·SQL 문·postgres 구현)을 찾아 이유를 돌려준다
package tangostd

import "regexp"

// dbContractChecks are the independent signs that an interface.yaml makes a
// package's injected store a SQL database. Any one is a violation.
var dbContractChecks = []struct {
	re     *regexp.Regexp
	reason string
}{
	{regexp.MustCompile(`(?m)^\s*-?\s*query:`), "SQL 포트(ports[].query)"},
	{regexp.MustCompile(`(?m)^\s*canonical_(ddl|queries):`), "canonical_ddl / canonical_queries"},
	{regexp.MustCompile(`(?i)\b(create|alter|drop)\s+(table|index)\b`), "DDL 문"},
	{regexp.MustCompile(`(?i)\binsert\s+into\b|\bdelete\s+from\b|\bupdate\s+\w+\s+set\b|\bselect\b.+?\bfrom\b`), "SQL 쿼리 문"},
	{regexp.MustCompile(`(?i)postgres`), "postgres 구현 계약"},
}

// dbContractReasons returns the reason of every check that content matches,
// in check order; nil when the file makes no DB contract.
func dbContractReasons(content string) []string {
	var out []string
	for _, c := range dbContractChecks {
		if c.re.MatchString(content) {
			out = append(out, c.reason)
		}
	}
	return out
}
