//ff:func feature=feature type=engine control=sequence
//ff:what TestFlags_IsEnabled_LegacyDefeat — tests internal staff defeats legacy browser rebuttal
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFlags_IsEnabled_LegacyDefeat(t *testing.T) {
	flags := NewFlags()

	g := toulmin.NewGraph("feature:dark-mode")
	beta := g.Rule(IsBetaUser).With(toulmin.InSpec{Name: "beta", Path: []string{"attributes", "beta"}})
	legacy := g.Counter(IsLegacyBrowser).With(toulmin.InSpec{Name: "legacy-browser", Path: []string{"attributes", "legacy_browser"}})
	internal := g.Except(IsInternalStaff).With(toulmin.InSpec{Name: "internal", Path: []string{"attributes", "internal"}})
	legacy.Attacks(beta)
	internal.Attacks(legacy)
	flags.Register("dark-mode", g)

	// beta + legacy + internal → internal defeats legacy → enabled
	ctx := &UserContext{Attributes: map[string]any{"beta": true, "legacy_browser": true, "internal": true}}
	enabled, err := flags.IsEnabled("dark-mode", ctx)
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !enabled {
		t.Error("expected enabled (internal defeats legacy)")
	}
}
