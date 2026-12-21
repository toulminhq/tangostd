from __future__ import annotations

from typing import Any
from tangine import Context, Fact, InSpec, MapContext, Specs, arg
import re2


def matches_pattern(ctx: Context, specs: Specs) -> tuple[float, Any]:
    try:
        value = arg(ctx, specs, "value", str)
        pattern = arg(ctx, specs, "pattern", str)
        return (1 if re2.search(pattern, value) else -1), value
    except (TypeError, ValueError, re2.error) as exc:
        return -1, exc


def count_exceeds(ctx: Context, specs: Specs) -> tuple[float, Any]:
    try:
        values = arg(ctx, specs, "value")
        maximum = arg(ctx, specs, "max", int)
        if not isinstance(values, (list, tuple, dict)):
            raise TypeError("expected a list, tuple or map")
        if type(maximum) is not int or maximum < 0:
            raise ValueError("max must be a nonnegative integer")
        n = len(values)
        return (1 if n > maximum else -1), Fact("value", f"count exceeds {maximum}", n)
    except (TypeError, ValueError) as exc:
        return -1, exc


def has_key(ctx: Context, specs: Specs) -> tuple[float, Any]:
    try:
        values = arg(ctx, specs, "value", dict)
        key = arg(ctx, specs, "key", str)
        if not all(isinstance(k, str) for k in values):
            raise TypeError("expected string keys")
        found = key in values
        return (1 if found else -1), Fact("value", "has key " + key, found)
    except (TypeError, ValueError) as exc:
        return -1, exc


def has_duplicates(ctx: Context, specs: Specs) -> tuple[float, Any]:
    try:
        values = arg(ctx, specs, "list")
        if not isinstance(values, (list, tuple)):
            raise TypeError("expected a string collection")
        first, seen = None, set()
        for index, value in enumerate(values):
            if not isinstance(value, str):
                raise TypeError(f"list[{index}] must be a string")
            if value in seen and first is None:
                first = value
            seen.add(value)
        return (1 if first is not None else -1), Fact("list", "duplicate string", first)
    except (TypeError, ValueError) as exc:
        return -1, exc


def each(ctx: Context, specs: Specs) -> None:
    items = arg(ctx, specs, "items")
    callback = arg(ctx, specs, "do")
    if not isinstance(items, (list, tuple)) or not callable(callback):
        raise TypeError("expected a list or tuple and a do function")
    for i, item in enumerate(items):
        child = MapContext()
        child.set("item", item)
        try:
            callback(child, Specs([InSpec("item", path=["item"])]))
        except Exception as exc:
            raise RuntimeError(f"Each[{i}]: {exc}") from exc
