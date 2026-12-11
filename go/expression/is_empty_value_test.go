//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsEmptyValue — nil·타입 있는 nil·빈 문자열·길이 0 목록과 맵은 비었고, 나머지는 비지 않았다
package expression

import "testing"

// TestIsEmptyValue covers every branch of isEmptyValue: nil, a slice or map
// by length, and any other value by its "%v" form.
func TestIsEmptyValue(t *testing.T) {
	var nilPtr *int
	cases := []struct {
		name string
		v    any
		want bool
	}{
		{"nil", nil, true},
		{"typed nil pointer", nilPtr, true},
		{"empty slice", []any{}, true},
		{"slice", []string{"a"}, false},
		{"empty map", map[string]int{}, true},
		{"map", map[string]int{"a": 1}, false},
		{"empty string", "", true},
		{"string", "a", false},
		{"zero number", int64(0), false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := isEmptyValue(c.v); got != c.want {
				t.Errorf("isEmptyValue(%#v) = %v, want %v", c.v, got, c.want)
			}
		})
	}
}
