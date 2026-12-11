"""클레임 판정(Go claim.go, claims_fact.go, claims_exp.go, identity_parts.go, rule_*.go,
claims_graph.go, first_rebuttal.go, check_claims.go). 판정은 toulmin 그래프다."""
from __future__ import annotations

import re
import time
from typing import Any

from toulmin import Context, EvalOption, Graph, MapContext, Specs, TraceEntry


def claim(m: Any, key: str) -> str:
    """m[key]가 문자열이면 그것, 아니면 ""."""
    v = m.get(key) if isinstance(m, dict) else None
    return v if isinstance(v, str) else ""


def claims_fact(ctx: Context, key: str) -> str:
    """check_claims가 그래프 맥락 "tokeninfo"에 넣은 클레임 하나("": 없음)."""
    return claim(ctx.get("tokeninfo"), key)


_INT = re.compile(r"[+-]?[0-9]+")


def claims_exp(ctx: Context) -> tuple[int, bool]:
    """exp 클레임(Unix 초 문자열, 앞뒤 공백 제거)을 푼다. 안 풀리면 (0, False)."""
    s = claims_fact(ctx, "exp").strip()
    if not _INT.fullmatch(s):
        return 0, False
    v = int(s)
    if not -(1 << 63) <= v < (1 << 63):
        return 0, False
    return v, True


def identity_parts(sub: str, email: str) -> tuple[str, str, int, bool]:
    """sub(공백 제거), email(공백 제거·소문자), email의 마지막 "@" 위치, 그리고
    sub가 비지 않고 email에 @ 앞뒤가 있고 둘 다 255바이트 이하인지."""
    sub = sub.strip()
    email = email.strip().lower()
    at = email.rfind("@")
    ok = sub != "" and 0 < at < len(email) - 1 and len(email.encode()) <= 255 and len(sub.encode()) <= 255
    return sub, email, at, ok


def _google_vouches(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """일반 규칙: Google이 답했으니 반박이 없으면 신원을 받아들인다."""
    return 1.0, None


def _audience_mismatch(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """aud가 맥락의 client-id가 아니면 반박한다(다른 앱용 토큰)."""
    if claims_fact(ctx, "aud") == ctx.get("client-id"):
        return -1.0, None
    return 1.0, ValueError("google: audience mismatch")


def _unexpected_issuer(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """iss가 accounts.google.com도 https://accounts.google.com도 아니면 반박한다."""
    if claims_fact(ctx, "iss") in ("accounts.google.com", "https://accounts.google.com"):
        return -1.0, None
    return 1.0, ValueError("google: unexpected issuer")


def _invalid_exp(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """exp가 정수가 아니면 반박한다."""
    if claims_exp(ctx)[1]:
        return -1.0, None
    return 1.0, ValueError("google: invalid exp")


def _token_expired(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """exp가 now(맥락의 Unix 초) 이하이면 반박한다. 안 풀리는 exp는 _invalid_exp의 몫."""
    exp, ok = claims_exp(ctx)
    if not ok or ctx.get("now") < exp:
        return -1.0, None
    return 1.0, ValueError("google: token expired")


def _email_not_verified(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """email-verified가 정확히 "true"가 아니면 반박한다."""
    if claims_fact(ctx, "email-verified") == "true":
        return -1.0, None
    return 1.0, ValueError("google: email not verified")


def _missing_identity(ctx: Context, specs: Specs) -> tuple[float, Any]:
    """sub와 email이 신원을 이루지 못하면 반박한다(identity_parts)."""
    if identity_parts(claims_fact(ctx, "sub"), claims_fact(ctx, "email"))[3]:
        return -1.0, None
    return 1.0, ValueError("google: missing subject or email")


def new_claims_graph() -> Graph:
    """클레임 판정: Google이 보증한 신원(_google_vouches)은 반박 규칙이 없으면 받아들인다.
    반박 규칙은 보고 순서로 선언한다. 여럿이 서면 앞의 것을 보고한다."""
    g = Graph("google:claims")
    vouched = g.rule(_google_vouches)
    for fn in (_audience_mismatch, _unexpected_issuer, _invalid_exp, _token_expired,
               _email_not_verified, _missing_identity):
        g.counter(fn).attacks(vouched)
    return g


# 시험이 평가가 실패하는 그래프로 바꿔 끼울 수 있게 변수로 둔다.
claims_graph = new_claims_graph()


def first_rebuttal(trace: list[TraceEntry] | None) -> Exception:
    """trace(선언 순서)에서 처음 활성화된 counter의 근거 오류. 없으면 일반 거절."""
    for e in trace or []:
        if isinstance(e.evidence, Exception) and e.role == "counter" and e.activated:
            return e.evidence
    return ValueError("google: claims rejected")


def check_claims(info: Any, client_id: str) -> dict[str, Any]:
    """tokeninfo 클레임을 client_id로 검사한다(빈 client_id는 모두 거절). 통과하면
    sub, 소문자 email, display-name(name, 없으면 email의 @ 앞, 100글자로 자름)을 돌려주고,
    아니면 첫 반박 오류를 던진다."""
    if client_id == "":
        raise ValueError("google: client id is not configured")
    ctx = MapContext()
    ctx.set("tokeninfo", info)
    ctx.set("client-id", client_id)
    ctx.set("now", int(time.time()))
    results = claims_graph.evaluate(ctx, EvalOption(trace=True))
    if results[0].verdict <= 0:
        raise first_rebuttal(results[0].trace)
    sub, email, at, _ = identity_parts(claim(info, "sub"), claim(info, "email"))
    name = claim(info, "name").strip()
    if name == "":
        name = email[:at]
    return {"sub": sub, "email": email, "display-name": name[:100]}
