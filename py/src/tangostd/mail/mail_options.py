from __future__ import annotations

from toulmin import Context, Specs, opt_arg


def _mail_options(ctx: Context, specs: Specs, label_name: str) -> tuple[str, str, str]:
    """send_account_mail와 send_security_notice가 함께 쓰는 선택 입력: label_name의 기록
    이름표, default-from, default-base-url. 없으면 ""."""
    label = opt_arg(ctx, specs, label_name, str)
    default_from = opt_arg(ctx, specs, "default-from", str)
    default_base = opt_arg(ctx, specs, "default-base-url", str)
    return label, default_from, default_base
