//ff:func feature=errors type=model control=sequence
//ff:what Wrap: 원인을 보존하는 ServiceError 생성
package errors

// Wrap constructs a ServiceError that preserves the underlying cause.
// Use this when translating a low-level error (sql.ErrNoRows, bcrypt mismatch)
// into a service-level error — the handler can log se.Cause while returning
// only Status/Code/Message to the client.
func Wrap(status int, code, message string, cause error) *ServiceError {
	return &ServiceError{Status: status, Code: code, Message: message, Cause: cause}
}
