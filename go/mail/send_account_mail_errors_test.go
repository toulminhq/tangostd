//ff:func feature=mail type=util control=iteration dimension=1
//ff:what TestSendAccountMailErrors — 필수 입력 누락, 입력 타입 오류, 템플릿 오류는 오류
package mail

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSendAccountMailErrors(t *testing.T) {
	t.Setenv("SMTP_HOST", "")
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	required := toulmin.Backing{in("subject", "s"), in("link-path", "/p"), in("body", "b")}
	ctx := toulmin.NewContext()
	for i := range required {
		if err := SendAccountMail(ctx, append(append(toulmin.Backing{}, required[:i]...), required[i+1:]...)); err == nil {
			t.Fatalf("expected error without %s", required[i].(toulmin.InSpec).Name)
		}
	}
	for _, name := range []string{"to", "token", "purpose", "default-from", "default-base-url"} {
		if err := SendAccountMail(ctx, append(toulmin.Backing{in(name, int64(1))}, required...)); err == nil {
			t.Fatalf("expected type error for %s", name)
		}
	}
	for _, src := range []string{"{{", `{{template "missing"}}`} {
		if err := SendAccountMail(ctx, toulmin.Backing{required[0], required[1], in("body", src)}); err == nil {
			t.Fatalf("expected template error for %q", src)
		}
	}
}
