//ff:func feature=mail type=util control=iteration dimension=1
//ff:what TestSendSecurityNotice — 알림을 보내고, 받는 이 없음·SMTP 꺼짐·발송 실패는 오류가 아니며, 입력·템플릿 오류는 오류
package mail

import (
	"strconv"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSendSecurityNotice(t *testing.T) {
	host, port, got := serveFakeSMTP(t)
	t.Setenv("SMTP_HOST", host)
	t.Setenv("SMTP_PORT", strconv.FormatInt(port, 10))
	t.Setenv("MAIL_FROM", "sec@x.test")
	t.Setenv("APP_BASE_URL", "")
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	required := toulmin.Backing{in("subject", "바뀜"), in("body", "이메일이 {{.detail}}(으)로 바뀌었습니다.\r\n보안 활동: {{.base}}/me/activity\r\n")}
	opts := toulmin.Backing{in("detail", "n@x.test"), in("kind", "email_changed"), in("default-base-url", "http://localhost:5173")}
	ctx := toulmin.NewContext()
	all := append(append(toulmin.Backing{in("to", "old@x.test")}, required...), opts...)
	if err := SendSecurityNotice(ctx, all); err != nil {
		t.Fatal(err)
	}
	msg := <-got
	for _, want := range []string{"From: sec@x.test", "To: old@x.test", "n@x.test(으)로", "http://localhost:5173/me/activity"} {
		if !strings.Contains(msg, want) {
			t.Fatalf("message lacks %q:\n%s", want, msg)
		}
	}
	t.Setenv("SMTP_PORT", closedPort(t))
	if err := SendSecurityNotice(ctx, append(toulmin.Backing{in("to", "")}, required...)); err != nil {
		t.Fatal(err)
	}
	if err := SendSecurityNotice(ctx, all); err != nil {
		t.Fatalf("a delivery failure must not be an error: %v", err)
	}
	t.Setenv("SMTP_HOST", "")
	if err := SendSecurityNotice(ctx, all); err != nil {
		t.Fatal(err)
	}
	for i := range required {
		if err := SendSecurityNotice(ctx, append(append(toulmin.Backing{}, required[:i]...), required[i+1:]...)); err == nil {
			t.Fatalf("expected error without %s", required[i].(toulmin.InSpec).Name)
		}
	}
	for _, name := range []string{"to", "detail", "kind"} {
		if err := SendSecurityNotice(ctx, append(toulmin.Backing{in(name, int64(1))}, required...)); err == nil {
			t.Fatalf("expected type error for %s", name)
		}
	}
	if err := SendSecurityNotice(ctx, toulmin.Backing{required[0], in("body", "{{")}); err == nil {
		t.Fatal("expected template error")
	}
}
