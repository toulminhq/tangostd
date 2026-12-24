//ff:func feature=errors type=model control=sequence
//ff:what ServiceError.Unwrap: 내부 원인(Cause) 노출
package errors

// Unwrap exposes Cause so `errors.Is`/`errors.As` traverse the wrapped chain.
func (e *ServiceError) Unwrap() error { return e.Cause }
