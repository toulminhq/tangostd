//ff:func feature=mfa type=util control=sequence
//ff:what TestSecretAAD — AAD는 "domain-totp-secret:userID"
package mfa

import "testing"

// TestSecretAAD covers secretAAD.
func TestSecretAAD(t *testing.T) {
	if got := string(secretAAD("nisabit", 42)); got != "nisabit-totp-secret:42" {
		t.Errorf("secretAAD = %q", got)
	}
}
