//ff:func feature=mail type=util control=sequence
//ff:what loadSMTPConfig — SMTP_HOST·SMTP_PORT(기본 587)·MAIL_FROM·APP_BASE_URL 을 읽는다 (SMTP_HOST 가 비면 발송 끔)
package mail

import (
	"os"
	"strconv"
	"strings"
)

// loadSMTPConfig reads SMTP_HOST, SMTP_PORT (587 when unset, invalid or not
// positive), MAIL_FROM (defaultFrom when unset) and APP_BASE_URL (trailing
// slashes removed; defaultBase when unset). ok is false when SMTP_HOST is
// empty: delivery is off (the development default), but base is still set.
func loadSMTPConfig(defaultFrom, defaultBase string) (cfg smtpConfig, ok bool) {
	cfg.host = strings.TrimSpace(os.Getenv("SMTP_HOST"))
	cfg.port = 587
	if p, err := strconv.Atoi(strings.TrimSpace(os.Getenv("SMTP_PORT"))); err == nil && p > 0 {
		cfg.port = p
	}
	cfg.from = strings.TrimSpace(os.Getenv("MAIL_FROM"))
	if cfg.from == "" {
		cfg.from = defaultFrom
	}
	cfg.base = strings.TrimRight(strings.TrimSpace(os.Getenv("APP_BASE_URL")), "/")
	if cfg.base == "" {
		cfg.base = strings.TrimRight(defaultBase, "/")
	}
	return cfg, cfg.host != ""
}
