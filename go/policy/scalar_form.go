//ff:func feature=policy type=util control=selection
//ff:what scalarForm — 문자열·json.Number·정수·실수 값을 비교용 십진 문자열로 (그 밖의 타입·nil 은 ok=false)
package policy

import (
	"reflect"
	"strconv"
)

// scalarForm returns the comparison form of v: a string kind (string,
// json.Number, named string types) as is; an integer kind in base 10; a float
// kind in plain decimal without exponent. So int64(5), "5" and
// json.Number("5") all give "5", while "05", "5.0" and json.Number("5e0")
// keep their own text and stay different. nil and any other kind give ok=false.
func scalarForm(v any) (string, bool) {
	rv := reflect.ValueOf(v)
	switch rv.Kind() {
	case reflect.String:
		return rv.String(), true
	case reflect.Int, reflect.Int8, reflect.Int16, reflect.Int32, reflect.Int64:
		return strconv.FormatInt(rv.Int(), 10), true
	case reflect.Uint, reflect.Uint8, reflect.Uint16, reflect.Uint32, reflect.Uint64, reflect.Uintptr:
		return strconv.FormatUint(rv.Uint(), 10), true
	case reflect.Float32, reflect.Float64:
		return strconv.FormatFloat(rv.Float(), 'f', -1, rv.Type().Bits()), true
	default:
		return "", false
	}
}
