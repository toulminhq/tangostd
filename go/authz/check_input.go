//ff:func feature=authz type=util control=sequence
//ff:what checkInput — 필수 입력과 선택 입력의 타입을 검증한다
package authz

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func checkInput(ctx toulmin.Context, backing toulmin.Backing) error {
	if _, err := toulmin.Arg[string](ctx, backing, "action"); err != nil {
		return err
	}
	if _, err := toulmin.Arg[string](ctx, backing, "resource"); err != nil {
		return err
	}
	if _, err := toulmin.OptArg[string](ctx, backing, "resource-id"); err != nil {
		return err
	}
	_, err := toulmin.OptArg[map[string]map[string]any](ctx, backing, "owners")
	return err
}
