//ff:func feature=errors type=model control=sequence
//ff:what ServiceError.Error: 중립 메시지 반환 (error 인터페이스)
package errors

// Error implements the error interface. Returns the neutral Message so
// callers that treat ServiceError opaquely still get a reasonable string.
func (e *ServiceError) Error() string { return e.Message }
