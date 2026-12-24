//ff:func feature=diagnostic type=parser control=sequence
//ff:what MustParseCodes — ParseCodes, 오류면 panic(패키지에 묻힌 codes.yaml용)
package diagnostic

// MustParseCodes is ParseCodes for a codes.yaml embedded in a package: an
// error is a bug of that package (its tests run ParseCodes too), so it
// panics.
func MustParseCodes(data []byte) []CodeInfo {
	infos, err := ParseCodes(data)
	if err != nil {
		panic(err)
	}
	return infos
}
