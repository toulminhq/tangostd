//ff:func feature=auth type=util control=selection
//ff:what plainNumbers — json.Number 를 정수면 int64, 아니면 float64 로 바꾼다 (맵·배열 안까지)
package auth

import "encoding/json"

// plainNumbers returns v with every json.Number replaced by an int64 when it
// is an integer that fits, else a float64; maps and slices are rebuilt.
// Other values are returned unchanged.
func plainNumbers(v any) any {
	switch x := v.(type) {
	case json.Number:
		if i, err := x.Int64(); err == nil {
			return i
		}
		f, _ := x.Float64()
		return f
	case map[string]any:
		out := make(map[string]any, len(x))
		for k, e := range x {
			out[k] = plainNumbers(e)
		}
		return out
	case []any:
		out := make([]any, len(x))
		for i, e := range x {
			out[i] = plainNumbers(e)
		}
		return out
	default:
		return v
	}
}
