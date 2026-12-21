from tangine import FuncEntry, Registry

from .send_account_mail import send_account_mail
from .send_email import send_email
from .send_security_notice import send_security_notice
from .send_template_email import send_template_email

# Funcs: TANGDOWN 문서가 이 패키지에서 부를 수 있는 함수 목록.
Funcs = Registry({
    "SendEmail": FuncEntry(fn=send_email, usage="""
in:
  host: string
  port: int64
  username: string
  password: string
  from: string
  to: string
  subject: string
  body: string
"""),
    "SendTemplateEmail": FuncEntry(fn=send_template_email, usage="""
in:
  to: string
  subject: string
  template-name: string
  data: any
"""),
    "SendAccountMail": FuncEntry(fn=send_account_mail, usage="""
in:
  to: string
  token: string
  subject: string
  link-path: string
  body: string
  purpose: string
  default-from: string
  default-base-url: string
out:
  accepted: bool
"""),
    "SendSecurityNotice": FuncEntry(fn=send_security_notice, usage="""
in:
  to: string
  subject: string
  body: string
  detail: string
  kind: string
  default-from: string
  default-base-url: string
"""),
})
