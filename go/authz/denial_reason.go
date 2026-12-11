//ff:func feature=authz type=util control=iteration dimension=1
//ff:what denialReason — 거부 판정 trace 에서 policyAllows(반박 규칙)의 근거 오류를 꺼낸다 (없으면 forbidden)
package authz

import (
	"errors"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// denialReason returns the evidence error of the counter (policyAllows) in a
// denial trace: why the policy did not allow. Without one it is "forbidden".
func denialReason(trace []toulmin.TraceEntry) error {
	for _, e := range trace {
		if err, ok := e.Evidence.(error); ok && e.Role == "counter" {
			return err
		}
	}
	return errors.New("forbidden")
}
