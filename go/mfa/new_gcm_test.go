//ff:func feature=mfa type=util control=sequence
//ff:what TestNewGCM — 키가 있으면 AES-256-GCM을 만들고, 키가 틀리면 오류
package mfa

import "testing"

// TestNewGCM covers both branches of newGCM.
func TestNewGCM(t *testing.T) {
	t.Setenv(testKeyEnv, "")
	if g, err := newGCM(testKeyEnv, "nisabit"); err == nil || g != nil {
		t.Fatalf("missing key: got (%v, %v), want an error", g, err)
	}
	t.Setenv(testKeyEnv, testKey)
	g, err := newGCM(testKeyEnv, "nisabit")
	if err != nil {
		t.Fatal(err)
	}
	if g.NonceSize() != 12 || g.Overhead() != 16 {
		t.Errorf("nonce %d, overhead %d", g.NonceSize(), g.Overhead())
	}
}
