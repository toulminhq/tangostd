//ff:func feature=mfa type=util control=sequence
//ff:what TestBackupHash — HMAC-SHA256(key, "userID:code")의 hex이고, 사용자나 코드가 다르면 값이 다르다
package mfa

import (
	"crypto/hmac"
	"crypto/sha256"
	"encoding/hex"
	"testing"
)

// TestBackupHash covers backupHash: the documented HMAC input and its binding
// to the user and the code.
func TestBackupHash(t *testing.T) {
	key := []byte("k")
	m := hmac.New(sha256.New, key)
	m.Write([]byte("42:abcd"))
	want := hex.EncodeToString(m.Sum(nil))
	if got := backupHash(key, 42, "abcd"); got != want {
		t.Errorf("backupHash = %s, want %s", got, want)
	}
	if backupHash(key, 43, "abcd") == want || backupHash(key, 42, "abce") == want {
		t.Error("another user or code must hash differently")
	}
}
