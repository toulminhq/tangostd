//ff:func feature=diagnostic type=util control=iteration dimension=1
//ff:what YAML 진단 목록을 코드별로 색인하고 실행별 결과 목록을 준비한다
package diagnostic

import (
	"fmt"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"go.yaml.in/yaml/v3"
)

func Begin(ctx toulmin.Context, b toulmin.Backing) error {
	raw, err := toulmin.Arg[string](ctx, b, "catalog")
	if err != nil {
		return err
	}
	var entries []struct{ Code, Severity, Summary, Message string }
	if err := yaml.Unmarshal([]byte(raw), &entries); err != nil {
		return err
	}
	codes := map[string]map[string]string{}
	for _, e := range entries {
		if e.Code == "" || codes[e.Code] != nil {
			return fmt.Errorf("invalid diagnostic code %q", e.Code)
		}
		codes[e.Code] = map[string]string{"severity": e.Severity, "summary": e.Summary, "message": e.Message}
	}
	if err := b.Set(ctx, "codes", codes); err != nil {
		return err
	}
	return b.Set(ctx, "findings", new([]map[string]string))
}
