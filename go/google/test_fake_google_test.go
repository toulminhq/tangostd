//ff:func feature=google type=util control=sequence
//ff:what fakeGoogle — 시험 도우미: Init 으로 상태·본문을 돌려주는 가짜 클라이언트를 넣고 받은 요청을 기록한다
package google

import (
	"io"
	"net/http"
	"strings"
	"testing"
)

func fakeGoogle(t *testing.T, status int, body string) *[]*http.Request {
	t.Helper()
	var seen []*http.Request
	Init(&http.Client{Transport: roundTripFunc(func(r *http.Request) (*http.Response, error) {
		seen = append(seen, r)
		return &http.Response{StatusCode: status, Body: io.NopCloser(strings.NewReader(body)), Header: http.Header{}}, nil
	})})
	t.Cleanup(func() { Init(nil) })
	return &seen
}
