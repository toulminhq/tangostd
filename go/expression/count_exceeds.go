//ff:func feature=expression type=rule control=selection
//ff:what CountExceeds — 배열·슬라이스·맵의 원소 수가 상한을 초과하는지 판정
package expression

import (
	"fmt"
	"reflect"

	"github.com/tangine/tangine/go/pkg/tangine"
)

// CountExceeds reports whether value has more than max elements. Typed nil
// maps and slices have zero elements. Invalid inputs return -1 with an error.
// The witness records the count without exposing the collection's contents.
func CountExceeds(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	value, err := tangine.Arg[any](ctx, backing, "value")
	if err != nil {
		return -1, err
	}
	max, err := tangine.Arg[int64](ctx, backing, "max")
	if err != nil {
		return -1, err
	}
	if max < 0 {
		return -1, fmt.Errorf("expression: max must be nonnegative, got %d", max)
	}

	v := reflect.ValueOf(value)
	switch v.Kind() {
	case reflect.Array, reflect.Slice, reflect.Map:
		count := int64(v.Len())
		fact := tangine.Fact{Where: "value", Expected: fmt.Sprintf("count exceeds %d", max), Actual: count}
		if count > max {
			return 1, fact
		}
		return -1, fact
	default:
		return -1, fmt.Errorf("expression: value must be an array, slice or map, got %T", value)
	}
}
