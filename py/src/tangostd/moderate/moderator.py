from __future__ import annotations

from .._verdict import minimum

from typing import Any

from toulmin import EvalOption, MapContext

from .model import Action, Content, ContentContext, ReviewResult


def _build_moderate_context(content: Content, cc: ContentContext) -> MapContext:
    """내용과 검수 사실을 toulmin Context로 옮긴다(Go buildModerateContext)."""
    ctx = MapContext()
    ctx.set("body", content.body)
    ctx.set("mediaURLs", content.media_urls)
    ctx.set("contentType", content.content_type)
    ctx.set("contentMetadata", content.metadata)
    ctx.set("author", cc.author)
    ctx.set("channel", cc.channel)
    ctx.set("metadata", cc.metadata)
    return ctx


class Moderator:
    """내용 검수 그래프를 평가한다(Go Moderator)."""

    def __init__(self, graph: Any) -> None:
        self.graph = graph

    def review(self, content: Content, cctx: ContentContext) -> ReviewResult:
        """내용을 검수한다(Go Review). verdict > 0.3 → ALLOW, 0 < verdict <= 0.3 → FLAG,
        그 밖과 결과 없음 → BLOCK. 그래프 평가 오류는 그대로 던진다."""
        results = self.graph.evaluate(_build_moderate_context(content, cctx), EvalOption(trace=True))
        if not results:
            return ReviewResult(allowed=False, verdict=-1, action=Action.BLOCK)
        v, trace = minimum(results)
        if v > 0.3:
            action = Action.ALLOW
        elif v > 0:
            action = Action.FLAG
        else:
            action = Action.BLOCK
        return ReviewResult(allowed=action is Action.ALLOW, verdict=v, action=action,
                            trace=trace)


def new_moderator(g: Any) -> Moderator:
    """검수 그래프로 Moderator를 만든다(Go NewModerator)."""
    return Moderator(g)
