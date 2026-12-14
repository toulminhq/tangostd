//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestFetchTokeninfoErrors — 모양이 틀린 토큰은 부르지 않고 401, Google 거절·본문 오류·전송 오류·주소 오류도 401, 입력 오류는 일반 오류
package google

import (
	"errors"
	"net/http"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFetchTokeninfoErrors(t *testing.T) {
	ctx := toulmin.NewContext()
	tok := func(s string) toulmin.Backing { return toulmin.Backing{toulmin.InSpec{Name: "id-token", Value: s}} }
	seen := fakeGoogle(t, 200, `{}`)
	for _, bad := range []string{"", "abc", "a.b", "a.b.c.d", "a..c", "a.b.c&aud=x", "a.b.c#x", "a b.c.d", "가.나.다", strings.Repeat("a", 4095) + ".b.c"} {
		if err := FetchTokeninfo(ctx, tok(bad)); statusOf(err) != 401 {
			t.Fatalf("token %q: got %v, want 401", bad, err)
		}
	}
	if len(*seen) != 0 {
		t.Fatalf("tokeninfo was called %d times for malformed tokens", len(*seen))
	}
	fakeGoogle(t, 400, `{"error":"invalid_token"}`)
	if err := FetchTokeninfo(ctx, tok("a.b.c")); statusOf(err) != 401 {
		t.Fatalf("google rejects: got %v", err)
	}
	fakeGoogle(t, 200, `not json`)
	if err := FetchTokeninfo(ctx, tok("a.b.c")); statusOf(err) != 401 {
		t.Fatalf("bad body: got %v", err)
	}
	Init(&http.Client{Transport: roundTripFunc(func(*http.Request) (*http.Response, error) { return nil, errors.New("down") })})
	if err := FetchTokeninfo(ctx, tok("a.b.c")); statusOf(err) != 401 {
		t.Fatalf("transport error: got %v", err)
	}
	t.Setenv("TANGOSTD_GOOGLE_TEST_BASE", "http://[::1")
	if err := FetchTokeninfo(ctx, append(tok("a.b.c"), toulmin.InSpec{Name: "base-url-env", Value: "TANGOSTD_GOOGLE_TEST_BASE"})); statusOf(err) != 401 {
		t.Fatalf("bad base url: got %v", err)
	}
	fakeGoogle(t, 200, `{}`)
	if err := FetchTokeninfo(ctx, append(tok("a.b.c"), toulmin.OutSpec{Name: "tokeninfo"})); err == nil {
		t.Fatal("expected output error")
	}
	for _, backing := range []toulmin.Backing{{}, tok("a.b.c")[:0], append(tok("a.b.c"), toulmin.InSpec{Name: "base-url-env", Value: int64(1)})} {
		if err := FetchTokeninfo(ctx, backing); err == nil || statusOf(err) != 0 {
			t.Fatalf("input error must be a plain error, got %v", err)
		}
	}
}
