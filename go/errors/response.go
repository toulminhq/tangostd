//ff:func feature=errors type=util control=sequence
//ff:what Response — do: stops a workflow with a *ServiceError carrying an HTTP status and message
package errors

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Response is the TANGO refusal do:
//
//	`X` 이 아니면 {code: 403, message: "exam_close"} 로 `error`.`Response` 한다
//
// It always returns an error, which stops the workflow. The error is a
// *ServiceError with Status = code and Message = message, so a host handler
// takes it out with errors.As and answers with that status and body. A
// missing or mistyped input is returned as a plain error instead.
func Response(ctx toulmin.Context, backing toulmin.Backing) error {
	code, err := toulmin.Arg[int64](ctx, backing, "code")
	if err != nil {
		return err
	}
	message, err := toulmin.Arg[string](ctx, backing, "message")
	if err != nil {
		return err
	}
	return New(int(code), "", message)
}
