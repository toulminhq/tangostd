//ff:func feature=google type=util control=sequence
//ff:what rejected — 시험 도우미: HTTP 상태 없이 인증 거부를 보고했는지 검사
package google

import (
	stderrors "errors"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
)

func rejected(err error) bool {
	var se *toulminerrors.ServiceError
	if stderrors.As(err, &se) {
		return se.Status == 0 && se.Code == "unauthorized"
	}
	return false
}
