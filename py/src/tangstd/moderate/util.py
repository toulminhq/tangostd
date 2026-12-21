from __future__ import annotations

import math
from typing import Any, Iterable, Optional

from tangine import Context, Specs, arg

from .model import Classifier, ClassifierSpec


def _arg_num(ctx: Context, specs: Specs, name: str) -> float:
    """입력 name을 수로 읽는다(Go argNum). int·float만(bool·None 제외), NaN·±Inf는 오류."""
    v, ok = specs.get(ctx, name)
    if not ok:
        raise ValueError(f'moderate: missing input "{name}"')
    if isinstance(v, bool) or not isinstance(v, (int, float)):
        raise TypeError(f'moderate: input "{name}": want a number, got {type(v).__name__}')
    n = float(v)
    if math.isnan(n) or math.isinf(n):
        raise ValueError(f'moderate: input "{name}": {n} is not a finite number')
    return n


def _spec_of(specs: Optional[Iterable[Any]], typ: type) -> Any:
    """specs에서 형이 typ인 첫 원소를 돌려준다. 없으면 None(Go specOf)."""
    for sp in specs or ():
        if isinstance(sp, typ):
            return sp
    return None


def _classify(ctx: Context, specs: Specs, category: str) -> float:
    """body 입력을 분류기로 category 점수를 낸다(Go classify). 분류기는 ClassifierSpec,
    없으면 classifier 입력. 입력 오류나 None 분류기는 오류."""
    body = arg(ctx, specs, "body", str)
    cs = _spec_of(specs, ClassifierSpec)
    c = cs.classifier if cs is not None else arg(ctx, specs, "classifier", Classifier)
    if c is None:
        raise ValueError("moderate: classifier is nil")
    return c.predict(body, category)
