//ff:func feature=mail type=util control=iteration dimension=1
//ff:what TestDeliver — 가짜 SMTP 서버로 제목을 UTF-8 B 인코딩해 보내고, 보내기 실패는 돌려주지 않고 기록만 한다
package mail

import (
	"mime"
	"strconv"
	"strings"
	"testing"
)

// TestDeliver covers both branches of deliver: a delivery to a fake SMTP
// server, and a failed delivery (closed port) that is only logged.
func TestDeliver(t *testing.T) {
	t.Setenv("SMTP_USERNAME", "u")
	t.Setenv("SMTP_PASSWORD", "p")
	host, port, got := serveFakeSMTP(t)
	deliver(smtpConfig{host: host, port: int(port), from: "a@x.test"}, "b@x.test", "안녕", "plain body", "test")
	msg := <-got
	for _, want := range []string{"From: a@x.test", "To: b@x.test", "Subject: " + mime.BEncoding.Encode("utf-8", "안녕"), "plain body"} {
		if !strings.Contains(msg, want) {
			t.Errorf("message %q lacks %q", msg, want)
		}
	}

	closed, err := strconv.Atoi(closedPort(t))
	if err != nil {
		t.Fatal(err)
	}
	deliver(smtpConfig{host: "127.0.0.1", port: closed, from: "a@x.test"}, "b@x.test", "Hi", "body", "test")
}
