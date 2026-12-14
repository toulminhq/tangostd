//ff:func feature=approve type=rule control=sequence
//ff:what IsUrgent — rule: 요청 메타데이터(request-metadata)의 urgent가 true면 +1, 아니면 -1
package approve

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsUrgent is a rule: +1 when request-metadata["urgent"] is true, -1
// otherwise (no key, a non-bool value or a typed nil map count as not urgent). A
// missing, null or mistyped input is -1 with the input error as evidence.
func IsUrgent(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	meta, err := toulmin.Arg[map[string]any](ctx, backing, "request-metadata")
	if err != nil {
		return -1, err
	}
	if urgent, _ := meta["urgent"].(bool); !urgent {
		return -1, nil
	}
	return 1, nil
}
