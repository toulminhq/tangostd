//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestTotpCode — RFC 6238 부록 B(SHA-1) 시험 벡터의 아래 6자리
package mfa

import "testing"

func TestTotpCode(t *testing.T) {
	key := []byte("12345678901234567890")
	cases := map[int64]string{
		59:          "287082",
		1111111109:  "081804",
		1111111111:  "050471",
		1234567890:  "005924",
		2000000000:  "279037",
		20000000000: "353130",
	}
	for ts, want := range cases {
		if got := totpCode(key, ts/30); got != want {
			t.Errorf("t=%d: got %s, want %s", ts, got, want)
		}
	}
}
