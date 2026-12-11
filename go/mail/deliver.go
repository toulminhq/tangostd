//ff:func feature=mail type=util control=sequence
//ff:what deliver — plain-text 메일을 SMTP 로 보내고 실패는 응답을 바꾸지 않게 서버 로그로만 남긴다
package mail

import (
	"fmt"
	"log/slog"
	"mime"
	"net/smtp"
	"os"
)

// deliver sends a plain-text mail (subject MIME B-encoded as UTF-8) with
// PLAIN auth from SMTP_USERNAME and SMTP_PASSWORD. A failure is logged with
// kind and not returned, so the caller's response does not reveal whether
// the address exists or delivery worked. The body is never logged.
func deliver(cfg smtpConfig, to, subject, body, kind string) {
	auth := smtp.PlainAuth("", os.Getenv("SMTP_USERNAME"), os.Getenv("SMTP_PASSWORD"), cfg.host)
	msg := fmt.Sprintf("From: %s\r\nTo: %s\r\nSubject: %s\r\n\r\n%s", cfg.from, to, mime.BEncoding.Encode("utf-8", subject), body)
	addr := fmt.Sprintf("%s:%d", cfg.host, cfg.port)
	if err := smtp.SendMail(addr, auth, cfg.from, []string{to}, []byte(msg)); err != nil {
		slog.Error("mail delivery failed", "kind", kind, "err", err)
	}
}
