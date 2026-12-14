//ff:func feature=moderate type=rule control=sequence
//ff:what TestIsVerifiedUser_NonAuthor — a non-Author author gives -1
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsVerifiedUser_NonAuthor(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("author", "not-an-author")
	got, _ := IsVerifiedUser(ctx, toulmin.Backing{toulmin.InSpec{Name: "verified", Path: []string{"author", "Verified"}}})
	if got != -1 {
		t.Errorf("got %v, want -1", got)
	}
}
