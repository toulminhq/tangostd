//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestHasDotDot — "../" 요소가 있는 File 경로는 거절하고, ".." 가 이름 일부인 경로·보통 경로는 그대로 받는다
package response

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasDotDot(t *testing.T) {
	cases := []struct {
		path string
		bad  bool
	}{
		{"uploads/../../etc/passwd", true},
		{"../secret", true},
		{"uploads\\..\\secret", true},
		{"/abs/..", true},
		{"uploads/a..b.txt", false},
		{"uploads/report.pdf", false},
		{"/var/data/x.csv", false},
	}
	for _, c := range cases {
		if got := hasDotDot(c.path); got != c.bad {
			t.Errorf("hasDotDot(%q) = %v", c.path, got)
		}
		err := File(toulmin.NewContext(), toulmin.Backing{toulmin.InSpec{Name: "path", Value: c.path}})
		if (err != nil) != c.bad {
			t.Errorf("File(%q): %v", c.path, err)
		}
	}
}
