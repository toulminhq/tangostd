//ff:func feature=errors type=model control=sequence
//ff:what New: 원인 없는 ServiceError 생성
package errors

// New constructs a ServiceError with no cause.
func New(status int, code, message string) *ServiceError {
	return &ServiceError{Status: status, Code: code, Message: message}
}
