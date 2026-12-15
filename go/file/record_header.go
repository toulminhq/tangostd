//ff:func feature=file type=util control=iteration dimension=1
//ff:what recordHeader — require distinct nonempty column names
package file

import (
	"fmt"
	"strings"
)

func recordHeader(names []string) error {
	seen := map[string]bool{}
	for _, n := range names {
		if strings.TrimSpace(n) == "" || seen[n] {
			return fmt.Errorf("invalid header field %q", n)
		}
		seen[n] = true
	}
	return nil
}
