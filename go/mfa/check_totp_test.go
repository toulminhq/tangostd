//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestCheckTotp — 앞뒤 한 칸 통과, 창 밖·재사용·숫자 아님 실패, 다른 사용자·다른 키·입력 누락·출력 실패는 오류
package mfa

import (
	"strings"
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestCheckTotp(t *testing.T) {
	t.Setenv(testKeyEnv, testKey)
	ctx := toulmin.NewContext()
	raw := []byte("12345678901234567890")
	enc, err := encryptSecret(testKeyEnv, "nisabit", 42, raw)
	if err != nil {
		t.Fatal(err)
	}
	fixed := time.Unix(1_800_000_000, 0)
	now = func() time.Time { return fixed }
	defer func() { now = time.Now }()
	step := fixed.Unix() / 30
	check := func(uid int64, code string, last int64, rest ...toulmin.Spec) (bool, int64, error) {
		backing := keyBacking(in("user-id", uid), in("secret-enc", enc), in("code", code), in("last-used-step", last), out("failed"), out("step"))
		err := CheckTotp(ctx, append(backing, rest...))
		f, _ := ctx.Get("failed")
		s, _ := ctx.Get("step")
		fb, _ := f.(bool)
		si, _ := s.(int64)
		return fb, si, err
	}
	for _, off := range []int64{-1, 0, 1} {
		if failed, got, err := check(42, " "+totpCode(raw, step+off)[:3]+" "+totpCode(raw, step+off)[3:], 0); err != nil || failed || got != step+off {
			t.Fatalf("offset %d: %v %d %v", off, failed, got, err)
		}
	}
	if failed, got, _ := check(42, totpCode(raw, step+2), 0); !failed || got != 0 {
		t.Fatal("codes outside the window must fail")
	}
	if failed, _, _ := check(42, totpCode(raw, step), step); !failed {
		t.Fatal("a code for an already used step must fail (replay)")
	}
	for _, bad := range []string{"12a456", "12345", "1234567"} {
		if failed, _, _ := check(42, bad, 0); !failed {
			t.Fatalf("code %q must fail", bad)
		}
	}
	if _, _, err := check(43, totpCode(raw, step), 0); err == nil {
		t.Fatal("a secret moved to another user must not decrypt")
	}
	all := keyBacking(in("user-id", int64(42)), in("secret-enc", enc), in("code", "000000"), in("last-used-step", int64(0)))
	for i := range all {
		if err := CheckTotp(ctx, append(append(toulmin.Backing{}, all[:i]...), all[i+1:]...)); err == nil {
			t.Fatalf("expected error without %s", all[i].(toulmin.InSpec).Name)
		}
	}
	if err := CheckTotp(ctx, append(all, badOut("failed"))); err == nil {
		t.Fatal("expected output error")
	}
	t.Setenv(testKeyEnv, strings.Repeat("ab", 32))
	if _, _, err := check(42, totpCode(raw, step), 0); err == nil {
		t.Fatal("a different key must not decrypt")
	}
}
