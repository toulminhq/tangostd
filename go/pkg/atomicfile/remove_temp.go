//ff:func feature=atomicfile type=util control=sequence
//ff:what removeTemp — 임시 파일을 지우고 원래 오류를 돌려준다. 지우지 못했으면 그 오류도 붙인다
package atomicfile

import (
	"errors"
	"os"
)

// removeTemp removes the temporary file tmp after the failure cause and
// returns cause, joined with the removal's own error if there is one.
func removeTemp(tmp string, cause error) error {
	if err := os.Remove(tmp); err != nil {
		return errors.Join(cause, err)
	}
	return cause
}
