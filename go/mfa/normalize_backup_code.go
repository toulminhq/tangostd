//ff:func feature=mfa type=util control=sequence
//ff:what normalizeBackupCode — 백업 코드의 대소문자·하이픈·공백·탭을 무시한 꼴
package mfa

import "strings"

// normalizeBackupCode trims, removes "-", " " and "\t", and lower-cases.
func normalizeBackupCode(code string) string {
	r := strings.NewReplacer("-", "", " ", "", "\t", "")
	return strings.ToLower(r.Replace(strings.TrimSpace(code)))
}
