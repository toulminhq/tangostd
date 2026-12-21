#define _POSIX_C_SOURCE 200809L
#include <tangstd/mail.h>

static const tangine_func_entry entries[] = {
    {"SendEmail", NULL, tangstd_mail_send_email, "\nin:\n  host: string\n  port: int64\n  username: string\n  password: string\n  from: string\n  to: string\n  subject: string\n  body: string\n"},
    {"SendTemplateEmail", NULL, tangstd_mail_send_template_email, "\nin:\n  to: string\n  subject: string\n  template-name: string\n  data: any\n"},
    {"SendAccountMail", NULL, tangstd_mail_send_account_mail, "\nin:\n  to: string\n  token: string\n  subject: string\n  link-path: string\n  body: string\n  purpose: string\n  default-from: string\n  default-base-url: string\nout:\n  accepted: bool\n"},
    {"SendSecurityNotice", NULL, tangstd_mail_send_security_notice, "\nin:\n  to: string\n  subject: string\n  body: string\n  detail: string\n  kind: string\n  default-from: string\n  default-base-url: string\n"},
};

const tangine_registry tangstd_mail_funcs = {entries, sizeof entries / sizeof entries[0]};
