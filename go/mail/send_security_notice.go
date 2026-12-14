//ff:func feature=mail type=util control=sequence
//ff:what SendSecurityNotice — do: 계정 보안 알림 메일(토큰 없음)을 보낸다. 받는 이가 없거나 SMTP 가 꺼졌거나 실패해도 오류가 아니다
package mail

import (
	"log/slog"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// SendSecurityNotice is a do for security notices that carry no token (e.g.
// "your email was changed", sent to the old address). Inputs: to (optional;
// empty means nothing is sent), subject, body (a text/template source; dot
// has base = APP_BASE_URL and detail), and optional detail, kind (a log
// label), default-from and default-base-url. SMTP settings are those of
// SendAccountMail. It has no outputs; a delivery failure is only logged. A
// missing or mistyped required input or a template error is an error.
func SendSecurityNotice(ctx toulmin.Context, backing toulmin.Backing) error {
	to, err := toulmin.OptArg[string](ctx, backing, "to")
	if err != nil {
		return err
	}
	subject, err := toulmin.Arg[string](ctx, backing, "subject")
	if err != nil {
		return err
	}
	src, err := toulmin.Arg[string](ctx, backing, "body")
	if err != nil {
		return err
	}
	detail, err := toulmin.OptArg[string](ctx, backing, "detail")
	if err != nil {
		return err
	}
	kind, defaultFrom, defaultBase, err := mailOptions(ctx, backing, "kind")
	if err != nil {
		return err
	}
	cfg, ok := loadSMTPConfig(defaultFrom, defaultBase)
	body, err := renderBody(src, map[string]any{"base": cfg.base, "detail": detail})
	if err != nil {
		return err
	}
	if to == "" {
		return nil
	}
	if !ok {
		slog.Info("mail delivery disabled: SMTP_HOST is not set", "kind", kind)
		return nil
	}
	deliver(cfg, to, subject, body, kind)
	return nil
}
