//ff:type feature=diagnostic type=model
//ff:what Example — 진단 코드 예시 한 쌍(일으키는 입력, 고친 입력)
package diagnostic

// Example shows a diagnostic code on input: Bad triggers it, Good is the
// same input fixed. Either may be empty.
type Example struct {
	Bad  string `yaml:"bad"`
	Good string `yaml:"good"`
}
