//ff:func feature=errors type=util control=sequence
//ff:what TestResponse — returns a *ServiceError (errors.As) with status and message; input errors pass through
package errors

import (
	stderrors "errors"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestResponse(t *testing.T) {
	ctx := toulmin.NewContext()
	err := Response(ctx, toulmin.Backing{toulmin.InSpec{Name: "code", Value: int64(403)}, toulmin.InSpec{Name: "message", Value: "exam_close"}})
	var se *ServiceError
	if !stderrors.As(err, &se) || se.Status != 403 || se.Message != "exam_close" {
		t.Fatalf("got %#v", err)
	}
	var plain *ServiceError
	if err := Response(ctx, toulmin.Backing{}); err == nil || stderrors.As(err, &plain) {
		t.Fatalf("missing code: %v", err)
	}
	if err := Response(ctx, toulmin.Backing{toulmin.InSpec{Name: "code", Value: int64(400)}}); err == nil || err.Error() == "" {
		t.Fatalf("missing message: %v", err)
	}
}
