//ff:func feature=auth type=util control=sequence
//ff:what TestClaimsToMap — nil → 빈 맵, 구조체는 JSON 이름으로, 마샬 불가·객체 아닌 값은 오류
package auth

import (
	"encoding/json"
	"testing"
)

func TestClaimsToMap(t *testing.T) {
	m, err := claimsToMap(nil)
	if err != nil || m == nil || len(m) != 0 {
		t.Fatalf("nil: %v, %v", m, err)
	}
	m, err = claimsToMap(sampleClaim{UserID: 7, Email: "e"})
	if err != nil || m["user_id"] != json.Number("7") || m["email"] != "e" {
		t.Fatalf("struct: %v, %v", m, err)
	}
	m, err = claimsToMap(json.RawMessage(`{"k":"v"}`))
	if err != nil || m["k"] != "v" {
		t.Fatalf("raw: %v, %v", m, err)
	}
	if _, err := claimsToMap(make(chan int)); err == nil {
		t.Fatal("expected marshal error")
	}
	if _, err := claimsToMap("just a string"); err == nil {
		t.Fatal("expected error for non-object claims")
	}
}
