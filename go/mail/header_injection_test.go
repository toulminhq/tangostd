//ff:func feature=mail type=util control=sequence
//ff:what TestHeaderInjection — 제목의 CR/LF 로 헤더(Bcc)를 끼울 수 없고, 받는 이의 CR/LF 는 net/smtp 가 거절하며, 템플릿 데이터의 HTML 은 escape 된다
package mail

import (
	"strconv"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHeaderInjection(t *testing.T) {
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	evil := "Hi\r\nBcc: victim@evil.test"

	host, port, got := serveFakeSMTP(t)
	base := toulmin.Backing{in("host", host), in("port", port), in("from", "a@x.test"), in("body", "b")}
	if err := SendEmail(toulmin.NewContext(), append(base, in("to", "b@x.test"), in("subject", evil))); err != nil {
		t.Fatal(err)
	}
	msg := <-got
	if strings.Contains(msg, "\nBcc:") || strings.HasPrefix(msg, "Bcc:") || !strings.Contains(msg, "Subject: =?utf-8?b?") {
		t.Fatalf("SendEmail subject injected a header: %q", msg)
	}
	if err := SendEmail(toulmin.NewContext(), append(base, in("to", "b@x.test\r\nBcc: victim@evil.test"), in("subject", "Hi"))); err == nil {
		t.Fatal("CR/LF in to: want error")
	}

	host, port, got = serveFakeSMTP(t)
	t.Setenv("SMTP_HOST", host)
	t.Setenv("SMTP_PORT", strconv.FormatInt(port, 10))
	t.Setenv("SMTP_FROM", "a@x.test")
	backing := toulmin.Backing{in("to", "b@x.test"), in("subject", evil), in("template-name", "<p>{{.name}}</p>"),
		in("data", map[string]any{"name": `<a href="https://evil.test">click</a>`})}
	if err := SendTemplateEmail(toulmin.NewContext(), backing); err != nil {
		t.Fatal(err)
	}
	msg = <-got
	if strings.Contains(msg, "\nBcc:") || strings.Contains(msg, `<a href=`) || !strings.Contains(msg, "&lt;a href=") {
		t.Fatalf("SendTemplateEmail: %q", msg)
	}
}
