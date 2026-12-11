//ff:type feature=mail type=model
//ff:what smtpConfig — SendAccountMail·SendSecurityNotice 가 환경 변수에서 읽은 SMTP 서버·발신자·웹 주소
package mail

// smtpConfig is the SMTP server, sender and web base address read by
// loadSMTPConfig. The username and password are read only when sending.
type smtpConfig struct {
	host, from, base string
	port             int
}
