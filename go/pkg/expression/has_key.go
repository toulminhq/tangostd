//ff:func feature=expression type=rule control=sequence
//ff:what HasKey — 문자열 키가 맵에 존재하는지 판정하며 nil이나 false 값도 존재로 처리한다
package expression

import (
	"fmt"
	"reflect"

	"github.com/tangine/tangine/go/pkg/tangine"
)

// HasKey checks the presence of a key, irrespective of the stored value.
// Both the key and the map key type may be defined string types. Evidence
// reports only presence and never copies the stored value.
func HasKey(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	value, err := tangine.Arg[any](ctx, backing, "value")
	if err != nil {
		return -1, err
	}
	key, err := tangine.Arg[any](ctx, backing, "key")
	if err != nil {
		return -1, err
	}
	m, k := reflect.ValueOf(value), reflect.ValueOf(key)
	if m.Kind() != reflect.Map || m.Type().Key().Kind() != reflect.String {
		return -1, fmt.Errorf("expression: value must be a map with string keys, got %T", value)
	}
	if k.Kind() != reflect.String {
		return -1, fmt.Errorf("expression: key must be a string, got %T", key)
	}
	found := m.MapIndex(k.Convert(m.Type().Key())).IsValid()
	fact := tangine.Fact{Where: "value", Expected: "has key " + k.String(), Actual: found}
	if found {
		return 1, fact
	}
	return -1, fact
}
