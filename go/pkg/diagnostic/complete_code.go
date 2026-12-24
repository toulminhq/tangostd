//ff:func feature=diagnostic type=parser control=sequence
//ff:what completeCode — codes.yaml 항목 하나에 수준·기본 상수 이름을 채우고 형식·중복·이름·요약을 검사한다
package diagnostic

import (
	"fmt"
	"go/token"
	"strings"
)

// completeCode fills c.Level (and c.Name when live and empty) and checks
// c against the codes and constant names seen so far, recording its own.
func completeCode(c *CodeInfo, codes, names map[string]bool) error {
	level, ok := CodeLevel(c.Code)
	if !ok {
		return fmt.Errorf("%q is not %s", c.Code, codeShapes)
	}
	c.Level = level
	if codes[c.Code] {
		return fmt.Errorf("%s listed twice", c.Code)
	}
	codes[c.Code] = true
	if c.Retired {
		return nil
	}
	if c.Name == "" {
		c.Name = "Code" + strings.ReplaceAll(c.Code, "-", "")
	}
	if !token.IsIdentifier(c.Name) || !token.IsExported(c.Name) {
		return fmt.Errorf("%s: name %q is not an exported Go identifier", c.Code, c.Name)
	}
	if names[c.Name] {
		return fmt.Errorf("%s: name %s used twice", c.Code, c.Name)
	}
	names[c.Name] = true
	if c.Summary == "" || strings.ContainsAny(c.Summary, "\r\n") {
		return fmt.Errorf("%s: summary must be one non-empty line", c.Code)
	}
	return nil
}
