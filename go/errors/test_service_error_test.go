//ff:func feature=errors type=model control=sequence
//ff:what TestNewPopulatesFields — New가 필드를 채우고 Error()가 Message를 반환하는지 검증
package errors

import "testing"

func TestNewPopulatesFields(t *testing.T) {
	e := New(402, "credit_insufficient", "Insufficient credits")
	if e.Status != 402 || e.Code != "credit_insufficient" || e.Message != "Insufficient credits" {
		t.Fatalf("fields mismatch: %+v", e)
	}
	if e.Cause != nil || e.Details != nil {
		t.Fatalf("expected zero Cause/Details, got %+v", e)
	}
	if e.Error() != "Insufficient credits" {
		t.Fatalf("Error() mismatch: %s", e.Error())
	}
}
