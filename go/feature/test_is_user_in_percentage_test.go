//ff:func feature=feature type=rule control=sequence
//ff:what TestIsUserInPercentage — tests IsUserInPercentage reading the user id through an InSpec ctx path, criterion as PercentageSpec
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsUserInPercentage(t *testing.T) {
	h := hashPercentage("user-123")
	ctx := toulmin.NewContext()
	ctx.Set("id", "user-123")
	id := toulmin.InSpec{Name: "user-id", Path: []string{"id"}}

	if got, _ := IsUserInPercentage(ctx, toulmin.Backing{id, &PercentageSpec{Percentage: 1.0}}); got != 1 {
		t.Errorf("100%% rollout: got %v, want 1", got)
	}
	if got, _ := IsUserInPercentage(ctx, toulmin.Backing{id, &PercentageSpec{Percentage: 0.0}}); got != -1 {
		t.Errorf("0%% rollout: got %v, want -1", got)
	}

	// deterministic
	got3, _ := IsUserInPercentage(ctx, toulmin.Backing{id, &PercentageSpec{Percentage: h + 0.01}})
	got4, _ := IsUserInPercentage(ctx, toulmin.Backing{id, &PercentageSpec{Percentage: h + 0.01}})
	if got3 != got4 {
		t.Error("expected deterministic result")
	}
}
