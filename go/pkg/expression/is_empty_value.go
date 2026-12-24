//ff:func feature=expression type=util control=selection
//ff:what isEmptyValue — nil(타입 있는 nil 포함), "%v" 꼴이 빈 값, 길이 0 인 슬라이스·맵이면 true
package expression

import (
	"fmt"
	"reflect"
)

// isEmptyValue reports whether v is empty for "is empty": nil or a typed
// nil, a value whose "%v" form is "", or a slice or map of length 0.
func isEmptyValue(v any) bool {
	if isNil(v) {
		return true
	}
	switch rv := reflect.ValueOf(v); rv.Kind() {
	case reflect.Slice, reflect.Map:
		return rv.Len() == 0
	default:
		return fmt.Sprintf("%v", v) == ""
	}
}
