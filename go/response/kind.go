//ff:type feature=response type=model
//ff:what Kind — what the response answers with (JSON, no content, redirect, file)
package response

// Kind is what a workflow answers with; the last response-kind do called wins.
// The zero Kind ("") means no kind do ran (only Header/Cookie, or nothing).
type Kind string

const (
	// KindJSON answers Body as JSON (JSON, JSONStatus).
	KindJSON Kind = "json"
	// KindNoContent answers 204 with no body (NoContent).
	KindNoContent Kind = "no-content"
	// KindRedirect answers Status with a Location header (Redirect).
	KindRedirect Kind = "redirect"
	// KindFile answers File as a download or inline stream (File).
	KindFile Kind = "file"
)
