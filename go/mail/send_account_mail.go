//ff:func feature=mail type=util control=sequence
//ff:what SendAccountMail — do: 계정 토큰 메일(재설정·인증·변경 확인 링크)을 보낸다. 받는 이·토큰이 없거나 SMTP 가 꺼졌거나 실패해도 accepted=true
package mail

import (
	"log/slog"
	"net/url"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// SendAccountMail is a do for account token mail. Inputs: to and token
// (optional; either empty means nothing is sent — e.g. an unregistered
// address, with the same response), subject, link-path (web path the token
// link opens, e.g. "/reset-password"), body (a text/template source; dot has
// link = APP_BASE_URL + link-path + "?token=" + query-escaped token, and
// token), and optional purpose (a log label), default-from and
// default-base-url (used when MAIL_FROM / APP_BASE_URL are unset). SMTP
// settings come from SMTP_HOST (empty: delivery off), SMTP_PORT,
// SMTP_USERNAME and SMTP_PASSWORD. It always writes accepted = true: a
// delivery failure is only logged. A missing or mistyped required input or
// a template error is an error.
func SendAccountMail(ctx toulmin.Context, backing toulmin.Backing) error {
	to, err := toulmin.OptArg[string](ctx, backing, "to")
	if err != nil {
		return err
	}
	token, err := toulmin.OptArg[string](ctx, backing, "token")
	if err != nil {
		return err
	}
	subject, err := toulmin.Arg[string](ctx, backing, "subject")
	if err != nil {
		return err
	}
	linkPath, err := toulmin.Arg[string](ctx, backing, "link-path")
	if err != nil {
		return err
	}
	src, err := toulmin.Arg[string](ctx, backing, "body")
	if err != nil {
		return err
	}
	purpose, defaultFrom, defaultBase, err := mailOptions(ctx, backing, "purpose")
	if err != nil {
		return err
	}
	cfg, ok := loadSMTPConfig(defaultFrom, defaultBase)
	link := cfg.base + linkPath + "?token=" + url.QueryEscape(token)
	body, err := renderBody(src, map[string]any{"link": link, "token": token})
	if err != nil {
		return err
	}
	if to == "" || token == "" {
		return backing.Set(ctx, "accepted", true)
	}
	if !ok {
		slog.Info("mail delivery disabled: SMTP_HOST is not set", "purpose", purpose)
		return backing.Set(ctx, "accepted", true)
	}
	deliver(cfg, to, subject, body, purpose)
	return backing.Set(ctx, "accepted", true)
}
