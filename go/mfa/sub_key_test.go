//ff:func feature=mfa type=util control=sequence
//ff:what TestSubKey — HMAC-SHA256(master, "domain mfa purpose")를 내고, 마스터 키가 틀리면 오류
package mfa

import (
	"bytes"
	"crypto/hmac"
	"crypto/sha256"
	"encoding/hex"
	"testing"
)

// TestSubKey covers both branches of subKey.
func TestSubKey(t *testing.T) {
	t.Setenv(testKeyEnv, "bad")
	if k, err := subKey(testKeyEnv, "nisabit", "totp-secret v1"); err == nil || k != nil {
		t.Fatalf("bad master key: got (%x, %v), want an error", k, err)
	}
	t.Setenv(testKeyEnv, testKey)
	k, err := subKey(testKeyEnv, "nisabit", "totp-secret v1")
	if err != nil {
		t.Fatal(err)
	}
	master, _ := hex.DecodeString(testKey)
	m := hmac.New(sha256.New, master)
	m.Write([]byte("nisabit mfa totp-secret v1"))
	if !bytes.Equal(k, m.Sum(nil)) {
		t.Errorf("subKey = %x", k)
	}
}
