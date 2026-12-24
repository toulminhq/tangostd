//ff:func feature=diagnostic type=test control=sequence
//ff:what Level constants distinct — LevelCheck ≠ LevelLint
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

// TestLevel_DistinctValues verifies that LevelCheck and LevelLint have distinct values.
func TestLevel_DistinctValues(t *testing.T) {
	if diagnostic.LevelCheck == diagnostic.LevelLint {
		t.Errorf("LevelCheck and LevelLint must differ, both=%q", diagnostic.LevelCheck)
	}
}
