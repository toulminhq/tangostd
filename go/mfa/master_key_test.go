//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestMasterKey — 다듬은 64자 hex는 32바이트 키, 없거나 hex가 아니거나 길이가 틀리면 오류
package mfa

import (
	"encoding/hex"
	"testing"
)

// TestMasterKey covers both branches of masterKey.
func TestMasterKey(t *testing.T) {
	cases := []struct {
		name    string
		value   string
		want    string
		wantErr bool
	}{
		{"valid", " " + testKey + " ", testKey, false},
		{"unset", "", "", true},
		{"not hex", "zz", "", true},
		{"short", "0001", "", true},
	}
	for _, c := range cases {
		t.Setenv(testKeyEnv, c.value)
		k, err := masterKey(testKeyEnv)
		if (err != nil) != c.wantErr || hex.EncodeToString(k) != c.want {
			t.Errorf("%s: masterKey = (%x, %v), want (%s, wantErr %v)", c.name, k, err, c.want, c.wantErr)
		}
	}
}
