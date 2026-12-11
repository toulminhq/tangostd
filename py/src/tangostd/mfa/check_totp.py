from __future__ import annotations

from toulmin import Context, Specs, arg

from . import _helpers as h


def check_totp(ctx: Context, specs: Specs) -> None:
    """TOTP 코드를 검사하는 do(Go CheckTotp).

    입력: user-id, secret-enc, code(공백 무시), last-used-step, key-env, domain.
    failed(bool)와 step(int)을 쓴다. 6자리 숫자가 아니거나 last-used-step보다 큰
    now-1..now+1 어느 step과도 맞지 않으면 failed=True, step=0. 맞으면 failed=False와
    그 step. 시크릿을 풀 수 없으면 실패 코드가 아니라 오류다.
    """
    user_id = arg(ctx, specs, "user-id", int)
    secret_enc = arg(ctx, specs, "secret-enc", str)
    code = arg(ctx, specs, "code", str)
    last_used = arg(ctx, specs, "last-used-step", int)
    key_env, domain = h.key_inputs(ctx, specs)
    key = h.decrypt_secret(key_env, domain, user_id, secret_enc)
    code = code.strip().replace(" ", "")
    matched = -1
    if len(code) == h.TOTP_DIGITS and code.strip("0123456789") == "":
        matched = h.match_step(key, code, int(h.now()) // h.TOTP_PERIOD, last_used)
    specs.set(ctx, "failed", matched < 0)
    specs.set(ctx, "step", max(matched, 0))
