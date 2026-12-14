//ff:func feature=mail type=util control=iteration dimension=1
//ff:what TestSendAccountMail — 토큰 링크 메일을 보내고 accepted=true, 받는 이·토큰 없음·SMTP 꺼짐·발송 실패도 accepted=true
package mail

import (
	"strconv"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSendAccountMail(t *testing.T) {
	host, port, got := serveFakeSMTP(t)
	t.Setenv("SMTP_HOST", host)
	t.Setenv("SMTP_PORT", strconv.FormatInt(port, 10))
	t.Setenv("MAIL_FROM", "")
	t.Setenv("APP_BASE_URL", "http://web.test/")
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	base := toulmin.Backing{in("subject", "[앱] 비밀번호 재설정"), in("link-path", "/reset-password"), in("body", "열어 주세요.\r\n\r\n{{.link}}\r\n\r\ntoken: {{.token}}\r\n"),
		in("purpose", "password_reset"), in("default-from", "no-reply@x.test"), in("default-base-url", "http://localhost:5173"),
		toulmin.OutSpec{Name: "accepted", Path: []string{"sent"}}}
	send := func(to, token string) bool {
		ctx := toulmin.NewContext()
		if err := SendAccountMail(ctx, append(toulmin.Backing{in("to", to), in("token", token)}, base...)); err != nil {
			t.Fatal(err)
		}
		v, _ := ctx.Get("sent")
		return v == true
	}
	if !send("a@x.test", "a+b") {
		t.Fatal("accepted must be true")
	}
	msg := <-got
	for _, want := range []string{"From: no-reply@x.test", "To: a@x.test", "Subject: =?utf-8?b?", "http://web.test/reset-password?token=a%2Bb", "token: a+b"} {
		if !strings.Contains(msg, want) {
			t.Fatalf("message lacks %q:\n%s", want, msg)
		}
	}
	t.Setenv("SMTP_PORT", closedPort(t))
	if !send("", "t") || !send("a@x.test", "") {
		t.Fatal("no recipient or token must be accepted without sending")
	}
	if !send("a@x.test", "t") {
		t.Fatal("a delivery failure must not change the response")
	}
	t.Setenv("SMTP_HOST", "")
	if !send("a@x.test", "t") {
		t.Fatal("disabled delivery must be accepted")
	}
}
