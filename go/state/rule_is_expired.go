//ff:func feature=state type=rule control=sequence
//ff:what IsExpired: 기준 expires-at(ExpirySpec 또는 in expires-at)이 지났으면 +1
package state

import (
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// IsExpired is a rule: +1 when the current time is after expires-at, -1
// otherwise. expires-at is also accepted as the typed Spec ExpirySpec (TANGO
// criterion clause or Go .With), looked up by type among backing; it wins over
// input expires-at. Without an ExpirySpec, expires-at is required: a missing
// or mistyped input gives -1 with the input error as evidence.
func IsExpired(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	var expiresAt time.Time
	var err error
	if es, ok := backing.Find("ExpirySpec").(*ExpirySpec); ok {
		expiresAt = es.ExpiresAt
	} else if expiresAt, err = toulmin.Arg[time.Time](ctx, backing, "expires-at"); err != nil {
		return -1, err
	}
	if !time.Now().After(expiresAt) {
		return -1, nil
	}
	return 1, nil
}
