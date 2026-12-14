//ff:func feature=authz type=util control=sequence
//ff:what Init — 인가 판정 함수와 소유권 매핑을 등록한다
package authz

import (
	"errors"
	"os"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

var globalPolicy func(toulmin.Context, toulmin.Backing) (float64, any)
var globalOwnerships []OwnershipMapping

// Init registers the trusted application rule before serving requests.
// Passing nil clears any previous rule.
func Init(policy func(toulmin.Context, toulmin.Backing) (float64, any), ownerships []OwnershipMapping) error {
	globalPolicy, globalOwnerships = policy, ownerships
	if policy == nil && os.Getenv("DISABLE_AUTHZ") != "1" {
		return errors.New("authz policy is required")
	}
	return nil
}
