//ff:func feature=policy type=util control=iteration dimension=1
//ff:what TestScalarForm — 문자열·json.Number·정수·실수의 비교 형태, nil·다른 타입은 ok=false
package policy

import (
	"encoding/json"
	"testing"
)

func TestScalarForm(t *testing.T) {
	type role string
	type userID int64
	cases := []struct {
		in   any
		want string
		ok   bool
	}{
		{"u1", "u1", true},
		{"", "", true},
		{role("admin"), "admin", true},
		{json.Number("42"), "42", true},
		{int(5), "5", true},
		{int8(-5), "-5", true},
		{int16(5), "5", true},
		{int32(5), "5", true},
		{int64(9007199254740993), "9007199254740993", true},
		{userID(7), "7", true},
		{uint(5), "5", true},
		{uint8(5), "5", true},
		{uint16(5), "5", true},
		{uint32(5), "5", true},
		{uint64(18446744073709551615), "18446744073709551615", true},
		{uintptr(5), "5", true},
		{float32(0.1), "0.1", true},
		{float64(1234567), "1234567", true},
		{float64(5.5), "5.5", true},
		{nil, "", false},
		{true, "", false},
		{[]string{"5"}, "", false},
		{struct{}{}, "", false},
		{new(int64), "", false},
	}
	for _, c := range cases {
		got, ok := scalarForm(c.in)
		if got != c.want || ok != c.ok {
			t.Errorf("%T(%v): got %q,%v want %q,%v", c.in, c.in, got, ok, c.want, c.ok)
		}
	}
}
