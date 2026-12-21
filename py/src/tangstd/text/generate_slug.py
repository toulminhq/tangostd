from __future__ import annotations

from slugify import slugify
from tangine import Context, Specs, arg


def generate_slug(ctx: Context, specs: Specs) -> None:
    """text를 읽어 slug(소문자, 하이픈 구분, 음역)를 쓴다(Go GenerateSlug; gosimple/slug 대신 python-slugify)."""
    text = arg(ctx, specs, "text", str)
    specs.set(ctx, "slug", slugify(text))
