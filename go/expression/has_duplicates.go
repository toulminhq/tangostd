//ff:func feature=expression type=rule control=iteration dimension=1
//ff:what HasDuplicates — 문자열 목록에 중복이 있는지 판정하고 첫 중복 값을 근거로 남긴다
package expression

import (
	"fmt"
	"reflect"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// HasDuplicates checks a list of exact string identifiers, including empty
// strings. The first repeated value is evidence. Validate the entire list
// even after a match so a malformed tail cannot pass as a valid list.
func HasDuplicates(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	input, err := toulmin.Arg[any](ctx, backing, "list")
	if err != nil {
		return -1, err
	}
	list := reflect.ValueOf(input)
	if list.Kind() != reflect.Slice && list.Kind() != reflect.Array {
		return -1, fmt.Errorf("expression: list must be a string collection, got %T", input)
	}
	kind := list.Type().Elem().Kind()
	if kind != reflect.String && kind != reflect.Interface {
		return -1, fmt.Errorf("expression: list must contain strings, got %T", input)
	}
	fact := toulmin.Fact{Where: "list", Expected: "duplicate string"}
	seen := make(map[string]bool, list.Len())
	for i := 0; i < list.Len(); i++ {
		item := reflect.ValueOf(list.Index(i).Interface())
		if item.Kind() != reflect.String {
			return -1, fmt.Errorf("expression: list[%d] must be a string", i)
		}
		name := item.String()
		if seen[name] && fact.Actual == nil {
			fact.Actual = name
		}
		seen[name] = true
	}
	if fact.Actual != nil {
		return 1, fact
	}
	return -1, fact
}
