//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsNil — nil과 타입 있는 nil(포인터·맵·슬라이스·함수·채널)은 nil이고, 값과 nil이 될 수 없는 종류는 아니다
package expression

import "testing"

// TestIsNil covers every branch of isNil: untyped nil, each nilable kind as
// nil and non-nil, and a kind that cannot be nil.
func TestIsNil(t *testing.T) {
	var (
		p  *int
		m  map[string]int
		s  []int
		f  func()
		ch chan int
	)
	one := 1
	cases := []struct {
		name string
		v    any
		want bool
	}{
		{"untyped nil", nil, true},
		{"nil pointer", p, true},
		{"nil map", m, true},
		{"nil slice", s, true},
		{"nil func", f, true},
		{"nil chan", ch, true},
		{"pointer", &one, false},
		{"empty slice", []int{}, false},
		{"int", 0, false},
		{"string", "", false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := isNil(c.v); got != c.want {
				t.Errorf("isNil(%#v) = %v, want %v", c.v, got, c.want)
			}
		})
	}
}
