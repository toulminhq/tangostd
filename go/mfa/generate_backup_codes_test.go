//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestGenerateBackupCodesSkipsDuplicates — 같은 난수가 다시 나오면 버리고 서로 다른 코드 10개를 채운다
package mfa

import (
	"bytes"
	"crypto/rand"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestGenerateBackupCodesSkipsDuplicates(t *testing.T) {
	t.Setenv(testKeyEnv, testKey)
	stream := bytes.Repeat([]byte{0}, 14)
	for i := byte(1); i <= 10; i++ {
		stream = append(stream, bytes.Repeat([]byte{i}, 7)...)
	}
	saved := rand.Reader
	rand.Reader = bytes.NewReader(stream)
	defer func() { rand.Reader = saved }()
	ctx := toulmin.NewContext()
	if err := GenerateBackupCodes(ctx, keyBacking(in("user-id", int64(1)), out("codes"))); err != nil {
		t.Fatal(err)
	}
	c, _ := ctx.Get("codes")
	codes := c.([]string)
	if len(codes) != 10 || codes[0] != "aaaaa-aaaaa" || codes[1] == codes[0] {
		t.Fatalf("codes %v", codes)
	}
}
