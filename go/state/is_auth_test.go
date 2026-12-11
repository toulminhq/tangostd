//ff:func feature=state type=rule control=sequence
//ff:what isAuth — test helper auth function stub
package state

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func isAuth(ctx toulmin.Context, specs toulmin.Specs) (float64, any) { return 1, nil }
