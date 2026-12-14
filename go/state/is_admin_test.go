//ff:func feature=state type=rule control=sequence
//ff:what isAdmin — test helper admin function stub
package state

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func isAdmin(ctx toulmin.Context, backing toulmin.Backing) (float64, any) { return 1, nil }
