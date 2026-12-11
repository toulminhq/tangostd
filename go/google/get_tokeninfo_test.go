//ff:func feature=google type=util control=sequence
//ff:what TestGetTokeninfo — 200 본문을 tokeninfo로 읽고, 잘못된 주소·허용 안 된 주소·전송 오류·200 아닌 상태·본문 오류는 오류
package google

import (
	"context"
	"errors"
	"net/http"
	"testing"
)

// TestGetTokeninfo covers every branch of getTokeninfo with an in-process
// client (fakeGoogle), so no network is used.
func TestGetTokeninfo(t *testing.T) {
	ctx := context.Background()

	if _, err := getTokeninfo(ctx, "http://[::1", "a.b.c"); err == nil {
		t.Fatal("bad base: want error")
	}
	seen := fakeGoogle(t, 200, `{}`)
	if _, err := getTokeninfo(ctx, "http://example.com", "a.b.c"); err == nil {
		t.Fatal("http base off loopback: want error")
	}
	if len(*seen) != 0 {
		t.Fatalf("disallowed base was called %d times", len(*seen))
	}

	Init(&http.Client{Transport: roundTripFunc(func(*http.Request) (*http.Response, error) { return nil, errors.New("down") })})
	if _, err := getTokeninfo(ctx, defaultBaseURL, "a.b.c"); err == nil {
		t.Fatal("transport error: want error")
	}

	fakeGoogle(t, 400, `{"error":"invalid_token"}`)
	if _, err := getTokeninfo(ctx, defaultBaseURL, "a.b.c"); err == nil {
		t.Fatal("status 400: want error")
	}

	fakeGoogle(t, 200, `not json`)
	if _, err := getTokeninfo(ctx, defaultBaseURL, "a.b.c"); err == nil {
		t.Fatal("bad body: want error")
	}

	seen = fakeGoogle(t, 200, `{"iss":"accounts.google.com","aud":"app","sub":"1","email":"a@b.c","email_verified":"true","exp":"9","name":"A"}`)
	info, err := getTokeninfo(ctx, "http://127.0.0.1:9", "a.b.c")
	if err != nil {
		t.Fatal(err)
	}
	want := tokeninfo{Iss: "accounts.google.com", Aud: "app", Sub: "1", Email: "a@b.c", EmailVerified: "true", Exp: "9", Name: "A"}
	if info != want {
		t.Errorf("info = %+v, want %+v", info, want)
	}
	if len(*seen) != 1 || (*seen)[0].URL.String() != "http://127.0.0.1:9/tokeninfo?id_token=a.b.c" {
		t.Errorf("requests = %v", *seen)
	}
}
