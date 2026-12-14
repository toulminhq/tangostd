//ff:func feature=moderate type=rule control=sequence
//ff:what TestIsEducational_Branches — a non-Channel channel gives -1
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsEducational_Branches(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("channel", "not-a-channel")
	got, _ := IsEducational(ctx, toulmin.Backing{toulmin.InSpec{Name: "channel-type", Path: []string{"channel", "Type"}}})
	if got != -1 {
		t.Errorf("got %v, want -1", got)
	}
}
