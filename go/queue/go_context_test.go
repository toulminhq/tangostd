//ff:type feature=queue type=model
//ff:what goContext — test toulmin Context that is also a context.Context (host request context)
package queue

import (
	"context"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// goContext is a toulmin Context that also implements context.Context, the
// way a host hands its request context to do functions (toulmin.GoContext).
type goContext struct {
	context.Context
	*toulmin.MapContext
}
