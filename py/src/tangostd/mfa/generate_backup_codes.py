from __future__ import annotations

from toulmin import Context, Specs, arg

from . import _helpers as h


def generate_backup_codes(ctx: Context, specs: Specs) -> None:
    """백업 코드를 만드는 do(Go GenerateBackupCodes).

    입력: user-id, key-env, domain. codes(서로 다른 "xxxxx-xxxxx" 10개, 소문자 base32
    50비트; 한 번만 보여 준다)와 hashes(같은 순서의 HashBackupCode 해시; 이것만 저장)를
    쓴다. 마스터 키가 없거나 틀리면 오류.
    """
    user_id = arg(ctx, specs, "user-id", int)
    key_env, domain = h.key_inputs(ctx, specs)
    key = h.sub_key(key_env, domain, "backup-code v1")
    codes: list[str] = []
    hashes: list[str] = []
    seen: set[str] = set()
    while len(codes) < h.BACKUP_CODE_COUNT:
        s = h.lower_b32(h.random_bytes(7))[:10]
        if s in seen:
            continue
        seen.add(s)
        codes.append(s[:5] + "-" + s[5:])
        hashes.append(h.backup_hash(key, user_id, s))
    specs.set(ctx, "codes", codes)
    specs.set(ctx, "hashes", hashes)
