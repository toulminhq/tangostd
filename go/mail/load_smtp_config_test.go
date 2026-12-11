//ff:func feature=mail type=util control=sequence
//ff:what TestLoadSMTPConfig — 기본 포트 587·잘못된 포트 무시, MAIL_FROM·APP_BASE_URL 이 기본값보다 앞선다, SMTP_HOST 가 비면 끔
package mail

import "testing"

func TestLoadSMTPConfig(t *testing.T) {
	t.Setenv("SMTP_HOST", "")
	t.Setenv("SMTP_PORT", "-1")
	t.Setenv("MAIL_FROM", "")
	t.Setenv("APP_BASE_URL", "")
	cfg, ok := loadSMTPConfig("d@x.test", "http://default.test/")
	if ok || cfg.port != 587 || cfg.from != "d@x.test" || cfg.base != "http://default.test" {
		t.Fatalf("defaults: %+v %v", cfg, ok)
	}
	t.Setenv("SMTP_HOST", " smtp.test ")
	t.Setenv("SMTP_PORT", "2525")
	t.Setenv("MAIL_FROM", "m@x.test")
	t.Setenv("APP_BASE_URL", "https://app.test//")
	cfg, ok = loadSMTPConfig("d@x.test", "http://default.test")
	if !ok || cfg.host != "smtp.test" || cfg.port != 2525 || cfg.from != "m@x.test" || cfg.base != "https://app.test" {
		t.Fatalf("env: %+v %v", cfg, ok)
	}
}
