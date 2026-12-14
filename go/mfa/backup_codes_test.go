//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestBackupCodes — 서로 다른 코드 10개, 해시는 대소문자·공백 무시·사용자에 묶임, 입력 누락·키 없음·출력 실패는 오류
package mfa

import (
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestBackupCodes(t *testing.T) {
	t.Setenv(testKeyEnv, testKey)
	ctx := toulmin.NewContext()
	if err := GenerateBackupCodes(ctx, keyBacking(in("user-id", int64(5)), out("codes"), out("hashes"))); err != nil {
		t.Fatal(err)
	}
	c, _ := ctx.Get("codes")
	h, _ := ctx.Get("hashes")
	codes, hashes := c.([]string), h.([]string)
	if len(codes) != 10 || len(hashes) != 10 {
		t.Fatalf("got %d codes", len(codes))
	}
	seen := map[string]bool{}
	for i, code := range codes {
		if len(code) != 11 || code[5] != '-' || seen[code] {
			t.Fatalf("bad code %q", code)
		}
		seen[code] = true
		if err := HashBackupCode(ctx, keyBacking(in("user-id", int64(5)), in("code", " "+strings.ToUpper(code)+"\t"), out("hash"))); err != nil {
			t.Fatal(err)
		}
		if got, _ := ctx.Get("hash"); got != hashes[i] {
			t.Fatalf("hash of %q must ignore case and spacing", code)
		}
		_ = HashBackupCode(ctx, keyBacking(in("user-id", int64(6)), in("code", code), out("hash")))
		if got, _ := ctx.Get("hash"); got == hashes[i] {
			t.Fatal("hash must be bound to the user")
		}
	}
	gen := keyBacking(in("user-id", int64(5)))
	hash := keyBacking(in("user-id", int64(5)), in("code", "x"))
	missingInputs(t, GenerateBackupCodes, gen)
	missingInputs(t, HashBackupCode, hash)
	if err := HashBackupCode(ctx, keyBacking(in("user-id", int64(5)), in("code", 1))); err == nil {
		t.Fatal("expected code type error")
	}
	if err := GenerateBackupCodes(ctx, append(gen, badOut("codes"))); err == nil {
		t.Fatal("expected output error")
	}
	t.Setenv(testKeyEnv, "")
	if GenerateBackupCodes(ctx, gen) == nil {
		t.Fatal("missing key must be an error")
	}
	if HashBackupCode(ctx, hash) == nil {
		t.Fatal("missing key must be an error")
	}
}
