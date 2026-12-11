"""mail — SMTP 메일 보내기 do(Go tangostd/mail, smtplib + Jinja2 틀)."""
from .funcs import Funcs
from .send_account_mail import send_account_mail
from .send_email import send_email
from .send_security_notice import send_security_notice
from .send_template_email import send_template_email

__all__ = ["Funcs", "send_account_mail", "send_email", "send_security_notice", "send_template_email"]
