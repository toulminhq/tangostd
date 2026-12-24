//ff:func feature=errors type=model control=sequence
//ff:what TestWithDetailsAttaches — WithDetails가 세부 정보를 붙이는지 검증
package errors

import "testing"

func TestWithDetailsAttaches(t *testing.T) {
	e := New(400, "bad_request", "Bad request")
	e = WithDetails(e, map[string]any{"email": []string{"required"}})
	if e.Details["email"] == nil {
		t.Fatalf("details not attached: %+v", e.Details)
	}
}
