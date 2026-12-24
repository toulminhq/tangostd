//ff:type feature=errors type=model
//ff:what ServiceError — 서비스 계층 에러 (status/code/message/details/cause)
package errors

// ServiceError is the canonical error type returned by service-layer code
// (`@call` targets, SSaC-orchestrated handlers). Generated HTTP handlers
// type-assert on this to map errors onto OpenAPI `ErrorResponse` (error,
// code, details) with the right HTTP status.
//
// Cause is intentionally *not* exposed to the client — it's for server-side
// logging. Handlers typically unwrap ServiceError and emit
//
//	slog.Error("...", "err", se.Cause)
//
// while returning only Message/Code to the caller.
//
// Zero value is valid but meaningless (Status 0, empty strings). Use New or
// Wrap constructors.
type ServiceError struct {
	Status  int            // HTTP status to return
	Code    string         // machine-readable code, e.g. "credit_insufficient"
	Message string         // neutral human-readable message
	Details map[string]any // optional structured details (validation field errors, etc.)
	Cause   error          // internal cause (server-side only; never returned to client)
}
