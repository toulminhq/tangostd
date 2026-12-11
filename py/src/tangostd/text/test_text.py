import os

import pytest
from toulmin import InSpec, MapContext, OutSpec, Specs

from tangostd.text import Funcs, generate_slug, sanitize_html, truncate_text


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_generate_slug():
    ctx = MapContext()
    generate_slug(ctx, Specs([InSpec("text", value="Hello World"), OutSpec("slug", ["s"])]))
    assert ctx.get("s") == "hello-world"
    with pytest.raises(ValueError):
        generate_slug(ctx, Specs())


def test_sanitize_html():
    ctx = MapContext()
    sanitize_html(ctx, Specs([InSpec("html", value='<p onclick="x()">hi</p><script>evil()</script>'),
                              OutSpec("sanitized", ["h"])]))
    assert ctx.get("h") == "<p>hi</p>"
    with pytest.raises(ValueError):
        sanitize_html(ctx, Specs())


def test_truncate_text():
    out = OutSpec("truncated", ["t"])
    for text, mx, suffix, want in [("긴 문장입니다", 3, None, "긴 문..."), ("긴 문장입니다", 3, "…", "긴 문…"), ("짧다", 5, None, "짧다")]:
        ctx = MapContext()
        s = Specs([InSpec("text", value=text), InSpec("max-length", value=mx), out])
        if suffix is not None:
            s.append(InSpec("suffix", value=suffix))
        truncate_text(ctx, s)
        assert ctx.get("t") == want
    text = InSpec("text", value="abc")
    mx = InSpec("max-length", value=1)
    for s in [Specs(), Specs([text]), Specs([text, InSpec("max-length", value=-1)]),
              Specs([text, mx, InSpec("suffix", value=1)])]:
        with pytest.raises((ValueError, TypeError)):
            truncate_text(MapContext(), s)
