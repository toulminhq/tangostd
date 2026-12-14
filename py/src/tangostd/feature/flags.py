from __future__ import annotations

from .._verdict import minimum

from dataclasses import dataclass, field
from typing import Any, Optional

from toulmin import EvalOption, MapContext


@dataclass
class UserContext:
    """요청마다의 기능 판정 사실(Go UserContext). user는 어떤 형이든 된다."""
    user: Any = None
    id: str = ""
    region: str = ""
    attributes: Optional[dict[str, Any]] = None


@dataclass
class FeatureResult:
    """기능 판정 결과와 trace(Go FeatureResult)."""
    name: str = ""
    enabled: bool = False
    verdict: float = 0.0
    trace: list[Any] = field(default_factory=list)


def _build_feature_context(name: str, uc: UserContext) -> MapContext:
    """기능 이름과 UserContext를 toulmin Context로 옮긴다(Go buildFeatureContext)."""
    ctx = MapContext()
    ctx.set("featureName", name)
    ctx.set("user", uc.user)
    ctx.set("id", uc.id)
    ctx.set("region", uc.region)
    ctx.set("attributes", uc.attributes)
    return ctx


class Flags:
    """기능 플래그 그래프 목록(Go Flags). 등록 순서를 지킨다."""

    def __init__(self) -> None:
        self.features: dict[str, Any] = {}
        self.order: list[str] = []

    def register(self, name: str, g: Any) -> None:
        """기능 그래프를 등록한다. 같은 이름은 그래프만 바꾼다(Go Register)."""
        if name not in self.features:
            self.order.append(name)
        self.features[name] = g

    def _graph(self, name: str) -> Any:
        g = self.features.get(name)
        if g is None:
            raise KeyError(f"feature not registered: {name}")
        return g

    def is_enabled(self, name: str, uctx: UserContext) -> bool:
        """기능이 켜져 있는지(활성 결과의 최소 verdict > 0, 결과 없으면 False, Go IsEnabled).
        등록되지 않은 이름은 KeyError, 그래프 평가 오류는 그대로 던진다."""
        g = self._graph(name)
        results = g.evaluate(_build_feature_context(name, uctx))
        if not results:
            return False
        return minimum(results)[0] > 0

    def evaluate_trace(self, name: str, uctx: UserContext) -> FeatureResult:
        """기능 판정 결과를 trace와 함께 돌려준다(Go EvaluateTrace). 결과가 없으면
        verdict -1로 꺼짐. 등록되지 않은 이름은 KeyError, 그래프 평가 오류는 그대로 던진다."""
        g = self._graph(name)
        results = g.evaluate(_build_feature_context(name, uctx), EvalOption(trace=True))
        if not results:
            return FeatureResult(name=name, enabled=False, verdict=-1)
        v, trace = minimum(results)
        return FeatureResult(name=name, enabled=v > 0, verdict=v, trace=trace)

    def list(self, uctx: UserContext) -> list[str]:
        """켜진 기능 이름을 등록 순서대로 돌려준다(Go List). 오류는 그대로 던진다."""
        return [name for name in self.order if self.is_enabled(name, uctx)]


def new_flags() -> Flags:
    """빈 기능 플래그 목록을 만든다(Go NewFlags)."""
    return Flags()
