//ff:type feature=response type=model
//ff:what Value — the HTTP response a workflow builds in ctx["response"]: kind, status, body, headers, cookies
package response

import "net/http"

// Value is the response a workflow builds under the reserved ctx key
// "response" (read it with From). A response-kind do (JSON, JSONStatus,
// NoContent, Redirect, File) sets Kind and replaces Status, Body, Location and
// File; Header and Cookie/ClearCookie add to Headers and Cookies, which every
// do keeps, so they survive in any call order.
//
// Status 0 means the host answers with the operation's OpenAPI success
// status. Body is set for KindJSON, Location for KindRedirect, File for
// KindFile.
type Value struct {
	Kind     Kind
	Status   int
	Body     map[string]any
	Location string
	File     FileData
	Headers  http.Header
	Cookies  []*http.Cookie
}
