//ff:func feature=diagnostic type=util control=iteration dimension=1
//ff:what CLI 진단 목록을 출력하고 차단 수준의 개수를 돌려준다
package diagnostic

import (
	"encoding/json"
	"fmt"
	"github.com/tangine/tangine/go/pkg/tangine"
	"os"
)

func Report(ctx tangine.Context, b tangine.Backing) error {
	rows, err := tangine.Arg[*[]map[string]string](ctx, b, "findings")
	if err != nil {
		return err
	}
	level, err := tangine.Arg[string](ctx, b, "level")
	if err != nil {
		return err
	}
	format, _ := b.Get(ctx, "format")
	n := int64(0)
	out := make([]struct{ File, Rule, Level, Message string }, len(*rows))
	for i, r := range *rows {
		v := &out[i]
		v.File = r["subject"]
		v.Rule = r["code"]
		v.Level = r["severity"]
		v.Message = r["message"]
		if v.Level == level {
			n++
		}
		if format != "json" {
			fmt.Printf("[%s] %s: %s (%s)\n", v.Level, v.Rule, v.Message, v.File)
		}
	}
	if format == "json" {
		enc := json.NewEncoder(os.Stdout)
		enc.SetIndent("", "  ")
		if err := enc.Encode(out); err != nil {
			return err
		}
	} else if len(out) == 0 {
		fmt.Println("No violations found.")
	} else {
		fmt.Printf("\n%d violation(s) found.\n", len(out))
	}
	return b.Set(ctx, "count", n)
}
