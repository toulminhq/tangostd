//ff:func feature=moderate type=rule control=sequence
//ff:what TestIsNewsContext_NonChannel — a non-Channel channel gives -1
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsNewsContext_NonChannel(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("channel", "not-a-channel")
	got, _ := IsNewsContext(ctx, toulmin.Backing{toulmin.InSpec{Name: "channel-type", Path: []string{"channel", "Type"}}})
	if got != -1 {
		t.Errorf("got %v, want -1", got)
	}
}
