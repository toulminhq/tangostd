from __future__ import annotations

import os

from .ownership_mapping import OwnershipMapping

# 프로세스 전역 상태(Go globalPolicy, globalOwnerships).
_state: dict = {"policy": "", "ownerships": None}


def init(policy_path: str, ownerships: list[OwnershipMapping] | None) -> None:
    """정책 파일을 읽고 ownerships를 저장한다(Go Init).

    ownerships는 늘 저장한다. DISABLE_AUTHZ=1이면 정책을 읽지 않는다. policy_path가
    비면 OPA_POLICY_PATH를 쓴다. 둘 다 없거나 파일을 읽지 못하면 오류.
    Python 포트에는 rego 평가기가 없어 Check를 옮기지 않았으므로, 읽은 정책은 저장만 한다.
    """
    _state["ownerships"] = ownerships
    if os.environ.get("DISABLE_AUTHZ") == "1":
        return
    if policy_path == "":
        policy_path = os.environ.get("OPA_POLICY_PATH", "")
    if policy_path == "":
        raise ValueError("OPA policy path is required (pass argument or set OPA_POLICY_PATH; set DISABLE_AUTHZ=1 to skip)")
    try:
        with open(policy_path, encoding="utf-8") as f:
            data = f.read()
    except OSError as e:
        raise OSError(f"read OPA policy {policy_path}: {e}") from e
    _state["policy"] = data
