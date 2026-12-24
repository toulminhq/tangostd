//ff:func feature=diagnostic type=parser control=iteration dimension=1
//ff:what ParseCodes — codes.yaml을 엄격하게 읽어 CodeInfo 목록으로(수준·기본 상수 이름을 채우고 형식·중복·요약을 검사)
package diagnostic

import (
	"bytes"
	"errors"
	"fmt"
	"io"

	"go.yaml.in/yaml/v3"
)

// ParseCodes reads a codes.yaml: a YAML list of CodeInfo entries in code
// order. Unknown keys are errors. Each entry gets its Level from the kind
// letter of its code and, unless retired, a default Name. An error names
// the first entry that is not a valid code, repeats a code or a constant
// name, has a name that is not an exported Go identifier, or (when live)
// has no one-line summary.
func ParseCodes(data []byte) ([]CodeInfo, error) {
	var infos []CodeInfo
	dec := yaml.NewDecoder(bytes.NewReader(data))
	dec.KnownFields(true)
	if err := dec.Decode(&infos); err != nil && !errors.Is(err, io.EOF) {
		return nil, fmt.Errorf("codes.yaml: %w", err)
	}
	codes, names := map[string]bool{}, map[string]bool{}
	for i := range infos {
		if err := completeCode(&infos[i], codes, names); err != nil {
			return nil, fmt.Errorf("codes.yaml: %w", err)
		}
	}
	return infos, nil
}
