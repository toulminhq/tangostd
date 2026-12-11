//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestDecryptSecret — 왕복, 접두사·base64·짧은 암호문·키 없음은 오류
package mfa

import (
	"encoding/base64"
	"testing"
)

func TestDecryptSecret(t *testing.T) {
	t.Setenv(testKeyEnv, testKey)
	enc, err := encryptSecret(testKeyEnv, "nisabit", 7, []byte("raw"))
	if err != nil {
		t.Fatal(err)
	}
	if got, err := decryptSecret(testKeyEnv, "nisabit", 7, enc); err != nil || string(got) != "raw" {
		t.Fatalf("round trip: %q %v", got, err)
	}
	if _, err := decryptSecret(testKeyEnv, "other", 7, enc); err == nil {
		t.Fatal("another domain must not decrypt")
	}
	for _, bad := range []string{"v2:abc", "v1:!!!", "v1:" + base64.StdEncoding.EncodeToString([]byte("short"))} {
		if _, err := decryptSecret(testKeyEnv, "nisabit", 7, bad); err == nil {
			t.Fatalf("expected error for %q", bad)
		}
	}
	t.Setenv(testKeyEnv, "abcd")
	if _, err := decryptSecret(testKeyEnv, "nisabit", 7, enc); err == nil {
		t.Fatal("short key must be an error")
	}
	if _, err := encryptSecret(testKeyEnv, "nisabit", 7, []byte("raw")); err == nil {
		t.Fatal("short key must be an error")
	}
}
