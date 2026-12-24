//ff:func feature=diagnostic type=util control=sequence
//ff:what Compare — 진단 정렬 순서(파일, 줄, 열, 코드)
package diagnostic

import "cmp"

// Compare orders diagnostics by file, line, column, then code. It returns
// a negative number, zero or a positive number like cmp.Compare. Ties are
// left to the caller: Sort keeps their original order.
func Compare(a, b Diagnostic) int {
	return cmp.Or(cmp.Compare(a.File, b.File), cmp.Compare(a.Line, b.Line), cmp.Compare(a.Col, b.Col), cmp.Compare(a.Code, b.Code))
}
