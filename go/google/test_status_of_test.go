//ff:func feature=google type=util control=sequence
//ff:what statusOf — 시험 도우미: errors.ServiceError 의 상태 (아니면 0)
package google

import (
	stderrors "errors"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
)

func statusOf(err error) int {
	var se *toulminerrors.ServiceError
	if stderrors.As(err, &se) {
		return se.Status
	}
	return 0
}
