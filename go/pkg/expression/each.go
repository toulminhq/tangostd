//ff:func feature=expression type=util control=iteration dimension=1
//ff:what Each — 배열이나 슬라이스의 각 원소를 독립 맥락에서 순서대로 실행한다
package expression

import (
	"context"
	"fmt"
	"reflect"

	"github.com/tangine/tangine/go/pkg/tangine"
)

// Each calls do in index order with a fresh context and an item input
// bound to ctx["item"]. Parent keys are not copied. Items are not deep
// copied. The first callback error stops iteration without undoing effects.
func Each(ctx tangine.Context, backing tangine.Backing) error {
	items, err := tangine.Arg[any](ctx, backing, "items")
	if err != nil {
		return err
	}
	list := reflect.ValueOf(items)
	if list.Kind() != reflect.Slice && list.Kind() != reflect.Array {
		return fmt.Errorf("Each: expected slice or array, got %T", items)
	}
	do, err := tangine.Arg[func(tangine.Context, tangine.Backing) error](ctx, backing, "do")
	if err != nil {
		return err
	}
	if do == nil {
		return fmt.Errorf("Each: nil callback")
	}
	parent := tangine.GoContext(ctx)
	for i := 0; i < list.Len(); i++ {
		if err := parent.Err(); err != nil {
			return err
		}
		child := struct {
			context.Context
			*tangine.MapContext
		}{parent, tangine.NewContext()}
		child.Set("item", list.Index(i).Interface())
		if err := do(child, tangine.Backing{tangine.InSpec{Name: "item", Path: []string{"item"}}}); err != nil {
			return fmt.Errorf("Each[%d]: %w", i, err)
		}
	}
	return nil
}
