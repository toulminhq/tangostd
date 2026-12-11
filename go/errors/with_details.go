//ff:func feature=errors type=model control=sequence
//ff:what WithDetails: ServiceError에 구조화된 세부 정보 첨부
package errors

// WithDetails attaches structured details (e.g. per-field validation errors)
// to an existing ServiceError and returns the same pointer for chaining.
// A nil receiver is returned unchanged.
func WithDetails(err *ServiceError, details map[string]any) *ServiceError {
	if err == nil {
		return nil
	}
	err.Details = details
	return err
}
