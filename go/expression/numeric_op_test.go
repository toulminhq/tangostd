//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNumericOp — 연산자마다 >·<·<=로 비교하고, 그 밖의 연산자는 >=로 비교한다
package expression

import "testing"

// TestNumericOp covers every case of numericOp, including the default
// ("is at least" and any other operator are >=).
func TestNumericOp(t *testing.T) {
	cases := []struct {
		op     string
		fv, tv float64
		want   bool
	}{
		{"is greater than", 2, 1, true},
		{"is greater than", 1, 1, false},
		{"is less than", 1, 2, true},
		{"is less than", 2, 2, false},
		{"is at most", 2, 2, true},
		{"is at most", 3, 2, false},
		{"is at least", 2, 2, true},
		{"is at least", 1, 2, false},
	}
	for _, c := range cases {
		if got := numericOp(c.op, c.fv, c.tv); got != c.want {
			t.Errorf("numericOp(%q, %v, %v) = %v, want %v", c.op, c.fv, c.tv, got, c.want)
		}
	}
}
