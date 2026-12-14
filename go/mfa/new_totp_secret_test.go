//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestNewTotpSecret — 비밀·암호문·otpauth URI 를 내고, 입력 누락·user-id 0·키 없음·출력 실패는 오류
package mfa

import (
	"net/url"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNewTotpSecret(t *testing.T) {
	t.Setenv(testKeyEnv, testKey)
	ctx := toulmin.NewContext()
	args := toulmin.Backing{in("user-id", int64(42)), in("account-name", "a@b.c"), in("issuer", "nisabit")}
	outs := toulmin.Backing{out("secret"), out("secret-enc"), out("otpauth-uri")}
	if err := NewTotpSecret(ctx, keyBacking(append(append(toulmin.Backing{}, args...), outs...)...)); err != nil {
		t.Fatal(err)
	}
	secret, _ := ctx.Get("secret")
	enc, _ := ctx.Get("secret-enc")
	uri, _ := ctx.Get("otpauth-uri")
	if !strings.HasPrefix(enc.(string), "v1:") || strings.Contains(enc.(string), secret.(string)) {
		t.Fatalf("secret must be stored encrypted: %q", enc)
	}
	u, err := url.Parse(uri.(string))
	if err != nil || u.Scheme != "otpauth" || u.Host != "totp" || u.Path != "/nisabit:a@b.c" || u.Query().Get("secret") != secret || u.Query().Get("issuer") != "nisabit" || u.Query().Get("digits") != "6" || u.Query().Get("period") != "30" || u.Query().Get("algorithm") != "SHA1" {
		t.Fatalf("bad otpauth uri %q", uri)
	}
	if raw, err := b32.DecodeString(secret.(string)); err != nil || len(raw) != 20 {
		t.Fatalf("secret %q: %v", secret, err)
	}
	all := keyBacking(args...)
	for i := range all {
		if err := NewTotpSecret(ctx, append(append(toulmin.Backing{}, all[:i]...), all[i+1:]...)); err == nil {
			t.Fatalf("expected error without %s", all[i].(toulmin.InSpec).Name)
		}
	}
	if err := NewTotpSecret(ctx, keyBacking(in("user-id", int64(0)), args[1], args[2])); err == nil {
		t.Fatal("expected error for user id 0")
	}
	for _, bad := range []string{"secret", "secret-enc", "otpauth-uri"} {
		if err := NewTotpSecret(ctx, keyBacking(args[0], args[1], args[2], badOut(bad))); err == nil {
			t.Fatalf("expected output error for %s", bad)
		}
	}
	t.Setenv(testKeyEnv, "")
	if err := NewTotpSecret(ctx, keyBacking(args...)); err == nil {
		t.Fatal("missing key must be an error")
	}
}
