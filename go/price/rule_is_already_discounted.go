//ff:func feature=price type=rule control=sequence
//ff:what IsAlreadyDiscounted — rule: 요청 메타데이터(request-metadata)의 discounted가 true면 +1, 아니면 -1
package price

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsAlreadyDiscounted is a rule: +1 when request-metadata["discounted"] is
// true, -1 otherwise (no key, a non-bool value or a typed nil map count as not
// discounted). A missing, null or mistyped input is -1 with the input error as
// evidence.
func IsAlreadyDiscounted(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	meta, err := toulmin.Arg[map[string]any](ctx, backing, "request-metadata")
	if err != nil {
		return -1, err
	}
	if discounted, _ := meta["discounted"].(bool); !discounted {
		return -1, nil
	}
	return 1, nil
}
