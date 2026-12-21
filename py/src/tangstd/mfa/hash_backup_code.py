from __future__ import annotations

from tangine import Context, Specs, arg

from . import _helpers as h


def hash_backup_code(ctx: Context, specs: Specs) -> None:
    """백업 코드 해시 do(Go HashBackupCode).

    입력: user-id, code(대소문자·하이픈·공백·탭 무시), key-env, domain. "backup-code v1"
    하위 키로 "<user-id>:<정규화 코드>"의 hex HMAC-SHA256을 hash에 쓴다.
    """
    user_id = arg(ctx, specs, "user-id", int)
    code = arg(ctx, specs, "code", str)
    key_env, domain = h.key_inputs(ctx, specs)
    key = h.sub_key(key_env, domain, "backup-code v1")
    specs.set(ctx, "hash", h.backup_hash(key, user_id, h.normalize_backup_code(code)))
