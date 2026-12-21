from __future__ import annotations

from tangine import Context, Specs, arg, opt_arg


def truncate_text(ctx: Context, specs: Specs) -> None:
    """text, max-length(글자 수), 선택 suffix(기본 "...")를 읽어 truncated를 쓴다(Go TruncateText).
    max-length 글자 이하면 그대로, 길면 max-length 글자로 자르고 suffix를 붙인다.
    max-length가 음수면 오류."""
    text = arg(ctx, specs, "text", str)
    max_length = arg(ctx, specs, "max-length", int)
    if max_length < 0:
        raise ValueError(f"text: max-length must not be negative, got {max_length}")
    suffix = opt_arg(ctx, specs, "suffix", str)
    if suffix == "":
        suffix = "..."
    if len(text) <= max_length:
        specs.set(ctx, "truncated", text)
        return
    specs.set(ctx, "truncated", text[:max_length] + suffix)
