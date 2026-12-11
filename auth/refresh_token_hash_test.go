//ff:func feature=auth type=util control=sequence
//ff:what TestRefreshTokenHash — sha256 hex 다이제스트 (빈 문자열의 알려진 값, 입력마다 다름)
package auth

import "testing"

func TestRefreshTokenHash(t *testing.T) {
	if got := refreshTokenHash(""); got != "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" {
		t.Fatalf("sha256(\"\") = %s", got)
	}
	if refreshTokenHash("a") == refreshTokenHash("b") {
		t.Fatal("different tokens must hash differently")
	}
}
