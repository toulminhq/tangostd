//ff:func feature=mail type=util control=sequence
//ff:what SendEmail — do: sends a plain-text email over SMTP with the given server settings
package mail

import (
	"fmt"
	"mime"
	"net/smtp"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func sendEmail
// @description SMTP를 통해 이메일을 발송한다

// SendEmail is a do: it sends a plain-text email through the SMTP server
// host:port with PLAIN auth. Inputs: host, port (int64), username and
// password (optional, "" when absent), from, to, subject, body. The subject
// is RFC 2047 B-encoded when it holds anything but printable ASCII, so a
// CR/LF in it cannot add a header (to and from are checked for CR/LF by
// net/smtp). It has no
// outputs; a missing or mistyped input or an SMTP failure is returned as an
// error. net/smtp takes no context.Context, so none is used.
func SendEmail(ctx toulmin.Context, backing toulmin.Backing) error {
	host, err := toulmin.Arg[string](ctx, backing, "host")
	if err != nil {
		return err
	}
	port, err := toulmin.Arg[int64](ctx, backing, "port")
	if err != nil {
		return err
	}
	username, err := toulmin.OptArg[string](ctx, backing, "username")
	if err != nil {
		return err
	}
	password, err := toulmin.OptArg[string](ctx, backing, "password")
	if err != nil {
		return err
	}
	from, err := toulmin.Arg[string](ctx, backing, "from")
	if err != nil {
		return err
	}
	to, err := toulmin.Arg[string](ctx, backing, "to")
	if err != nil {
		return err
	}
	subject, err := toulmin.Arg[string](ctx, backing, "subject")
	if err != nil {
		return err
	}
	body, err := toulmin.Arg[string](ctx, backing, "body")
	if err != nil {
		return err
	}
	auth := smtp.PlainAuth("", username, password, host)
	msg := fmt.Sprintf("From: %s\r\nTo: %s\r\nSubject: %s\r\n\r\n%s", from, to, mime.BEncoding.Encode("utf-8", subject), body)
	addr := fmt.Sprintf("%s:%d", host, port)
	return smtp.SendMail(addr, auth, from, []string{to}, []byte(msg))
}
