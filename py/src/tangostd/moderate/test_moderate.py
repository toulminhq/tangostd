import math
import os

import pytest
from toulmin import Graph, InSpec, MapContext, Specs

from tangostd.moderate import (
    Action, Author, Channel, ClassifierSpec, Content, ContentContext, Funcs, MinPostsSpec,
    TrustScoreSpec, contains_hate_speech, contains_nsfw, contains_spam, has_min_posts,
    is_adult_channel, is_educational, is_news_context, is_trusted_user, is_verified_user,
    new_moderator,
)
from tangostd.moderate.moderator import _build_moderate_context
from tangostd.moderate.util import _arg_num, _classify, _spec_of


class _MockClassifier:
    def __init__(self, scores=None):
        self.scores = scores or {}

    def predict(self, text: str, category: str) -> float:
        return self.scores.get(category, 0.0)


def _in(name, v):
    return InSpec(name, value=v)


def _p(name, *path):
    return InSpec(name, list(path))


def _ctx(**kv):
    c = MapContext()
    for k, v in kv.items():
        c.set(k, v)
    return c


def _err(ev):
    return isinstance(ev, Exception)


def _verified(g):
    return g.rule(is_verified_user).with_spec(_p("verified", "author", "verified"))


def test_funcs():
    Funcs.check(os.path.dirname(__file__))


def test_arg_num():
    ctx = MapContext()
    one = lambda v: Specs([_in("n", v)])  # noqa: E731
    assert _arg_num(ctx, one(0.25), "n") == 0.25
    assert _arg_num(ctx, one(7), "n") == 7
    for bad in ("x", math.nan, -math.inf, None, True):
        with pytest.raises((ValueError, TypeError)):
            _arg_num(ctx, one(bad), "n")
    with pytest.raises(ValueError):
        _arg_num(ctx, Specs([]), "n")


def test_classify():
    ctx = MapContext()
    mc = _MockClassifier({"spam": 0.9})
    body = _in("body", "buy now")
    assert _classify(ctx, Specs([body, ClassifierSpec(classifier=mc)]), "spam") == 0.9
    assert _classify(ctx, Specs([_in("classifier", mc), body]), "nsfw") == 0
    for specs in ([body], [body, _in("classifier", None)], [body, ClassifierSpec()],
                  [ClassifierSpec(classifier=mc)], [body, _in("classifier", "not-a-classifier")]):
        with pytest.raises((ValueError, TypeError)):
            _classify(ctx, Specs(specs), "spam")


def test_non_finite():
    ctx = MapContext()
    v, ev = is_trusted_user(ctx, Specs([_in("trust-score", math.inf), _in("min-score", 0.5)]))
    assert v == -1 and _err(ev)
    assert is_trusted_user(ctx, Specs([_in("trust-score", 0.9), _in("min-score", 0.5)]))[0] == 1


@pytest.mark.parametrize("rule,category,threshold", [
    (contains_hate_speech, "hate_speech", 0.8), (contains_nsfw, "nsfw", 0.8), (contains_spam, "spam", 0.7),
])
def test_classifier_rules(rule, category, threshold):
    ctx = MapContext()
    body = _in("body", "text")
    cls = lambda s: _MockClassifier({category: s})  # noqa: E731
    above = round(threshold + 0.01, 2)
    assert rule(ctx, Specs([body, ClassifierSpec(classifier=cls(above))])) == (1, above)
    assert rule(ctx, Specs([_in("classifier", cls(threshold)), body])) == (-1, threshold)
    v, ev = rule(ctx, Specs([body]))
    assert v == -1 and _err(ev)
    bp = _p("body", "body")
    v, ev = rule(_ctx(body="test"), Specs([bp]))
    assert v == -1 and _err(ev)
    v, ev = rule(_ctx(body=123), Specs([bp, ClassifierSpec(classifier=cls(0.95))]))
    assert v == -1 and _err(ev)
    assert rule(_ctx(body="test"), Specs([bp, ClassifierSpec(classifier=cls(0.2))]))[0] == -1
    assert rule(_ctx(body="test"), Specs([bp, ClassifierSpec(classifier=cls(0.95))]))[0] == 1


def test_has_min_posts_rule():
    ctx = MapContext()
    count = lambda v: _in("post-count", v)  # noqa: E731
    min_in = lambda v: _in("min-posts", v)  # noqa: E731
    assert has_min_posts(ctx, Specs([count(10), MinPostsSpec(min_posts=10)])) == (1, None)
    assert has_min_posts(ctx, Specs([MinPostsSpec(min_posts=10), count(5), min_in(1)])) == (-1, None)
    assert has_min_posts(ctx, Specs([count(100), min_in(10)])) == (1, None)
    for specs in ([count(100)], [count("many"), MinPostsSpec(min_posts=10)]):
        v, ev = has_min_posts(ctx, Specs(specs))
        assert v == -1 and _err(ev)
    cp = _p("post-count", "author", "post_count")
    v, ev = has_min_posts(_ctx(author=Author(post_count=100)), Specs([cp]))
    assert v == -1 and _err(ev)
    v, ev = has_min_posts(_ctx(author="not-an-author"), Specs([cp, MinPostsSpec(min_posts=10)]))
    assert v == -1 and _err(ev)
    for c, m, want in [(100, 10, 1), (5, 10, -1)]:
        assert has_min_posts(_ctx(author=Author(post_count=c)), Specs([cp, MinPostsSpec(min_posts=m)]))[0] == want


@pytest.mark.parametrize("rule,name,path", [
    (is_adult_channel, "age-gated", ("channel", "age_gated")),
    (is_verified_user, "verified", ("author", "verified")),
])
def test_flag_rules(rule, name, path):
    ctx = MapContext()
    assert rule(ctx, Specs([_in(name, True)])) == (1, None)
    assert rule(ctx, Specs([_in(name, False)])) == (-1, None)
    assert rule(ctx, Specs([])) == (-1, None)
    v, ev = rule(ctx, Specs([_in(name, "yes")]))
    assert v == -1 and _err(ev)
    specs = Specs([_p(name, *path)])
    assert rule(_ctx(**{path[0]: "not-an-object"}), specs)[0] == -1
    obj = Channel(age_gated=True) if path[0] == "channel" else Author(verified=True)
    assert rule(_ctx(**{path[0]: obj}), specs)[0] == 1
    obj = Channel() if path[0] == "channel" else Author()
    assert rule(_ctx(**{path[0]: obj}), specs)[0] == -1


@pytest.mark.parametrize("rule,want", [(is_educational, "education"), (is_news_context, "news")])
def test_channel_rules(rule, want):
    ctx = MapContext()
    one = lambda v: Specs([_in("channel-type", v)])  # noqa: E731
    assert rule(ctx, one(want)) == (1, None)
    assert rule(ctx, one("general")) == (-1, None)
    for specs in (Specs([]), one(1)):
        v, ev = rule(ctx, specs)
        assert v == -1 and _err(ev)
    cp = Specs([_p("channel-type", "channel", "type")])
    assert rule(_ctx(channel="not-a-channel"), cp)[0] == -1
    assert rule(_ctx(channel=Channel(type=want)), cp)[0] == 1
    assert rule(_ctx(channel=Channel(type="general")), cp)[0] == -1


def test_is_trusted_user_rule():
    ctx = MapContext()
    score = lambda v: _in("trust-score", v)  # noqa: E731
    min_in = lambda v: _in("min-score", v)  # noqa: E731
    assert is_trusted_user(ctx, Specs([score(0.9), TrustScoreSpec(min_score=0.9)])) == (1, None)
    assert is_trusted_user(ctx, Specs([TrustScoreSpec(min_score=0.9), score(0.5), min_in(0.1)])) == (-1, None)
    assert is_trusted_user(ctx, Specs([score(0.95), min_in(0.9)])) == (1, None)
    assert is_trusted_user(ctx, Specs([score(0), min_in(1)])) == (-1, None)
    for specs in ([score(0.95)], [score("high"), TrustScoreSpec(min_score=0.9)]):
        v, ev = is_trusted_user(ctx, Specs(specs))
        assert v == -1 and _err(ev)
    sp = _p("trust-score", "author", "trust_score")
    v, ev = is_trusted_user(_ctx(author=Author(trust_score=0.95)), Specs([sp]))
    assert v == -1 and _err(ev)
    v, ev = is_trusted_user(_ctx(author="not-an-author"), Specs([sp, TrustScoreSpec(min_score=0.9)]))
    assert v == -1 and _err(ev)
    for s, m, want in [(0.95, 0.9, 1), (0.5, 0.9, -1), (0.9, 0.9, 1)]:
        assert is_trusted_user(_ctx(author=Author(trust_score=s)), Specs([sp, TrustScoreSpec(min_score=m)]))[0] == want


def test_spec_of():
    ts = TrustScoreSpec(min_score=0.9)
    specs = Specs([_in("trust-score", 0.5), ts])
    assert _spec_of(specs, TrustScoreSpec) is ts
    assert _spec_of(specs, MinPostsSpec) is None
    assert _spec_of(None, TrustScoreSpec) is None


def test_specs():
    assert ClassifierSpec(classifier=_MockClassifier()).spec_name() == "ClassifierSpec"
    assert MinPostsSpec(min_posts=10).spec_name() == "MinPostsSpec"
    assert TrustScoreSpec(min_score=0.9).spec_name() == "TrustScoreSpec"
    for bad in (ClassifierSpec(), MinPostsSpec(min_posts=-1), TrustScoreSpec(min_score=-0.1),
                TrustScoreSpec(min_score=1.1)):
        with pytest.raises(ValueError):
            bad.validate()
    ClassifierSpec(classifier=_MockClassifier()).validate()
    MinPostsSpec(min_posts=5).validate()
    TrustScoreSpec(min_score=0.5).validate()


def test_build_moderate_context():
    content = Content(body="hello world", media_urls=["http://example.com/a.png"],
                      content_type="text", metadata={"lang": "en"})
    cc = ContentContext(author=Author(id="u1", verified=True, post_count=5, trust_score=0.8),
                        channel=Channel(id="c1", type="public"), metadata={"source": "web"})
    ctx = _build_moderate_context(content, cc)
    assert ctx.get("body") == "hello world"
    assert ctx.get("mediaURLs") == ["http://example.com/a.png"]
    assert ctx.get("contentType") == "text"
    assert ctx.get("contentMetadata") == {"lang": "en"}
    assert ctx.get("author") is cc.author
    assert ctx.get("channel") is cc.channel
    assert ctx.get("metadata") == {"source": "web"}


def _cc(**author):
    return ContentContext(author=Author(**author), channel=Channel(type="general"))


def test_review_allow():
    g = Graph("test:allow")
    _verified(g)
    r = new_moderator(g).review(Content(body="hello"), _cc(verified=True))
    assert r.action is Action.ALLOW and r.allowed and r.trace


def test_review_block():
    g = Graph("test:block")
    verified = _verified(g)
    cb = ClassifierSpec(classifier=_MockClassifier({"hate_speech": 0.95}))
    hate = g.counter(contains_hate_speech).with_spec(_p("body", "body")).with_spec(cb)
    hate.attacks(verified)
    r = new_moderator(g).review(Content(body="hate content"), _cc(verified=True))
    assert r.action is Action.BLOCK


def test_review_branches():
    def cycle_a(ctx, specs) -> tuple[float, object]:
        return 1, None

    def cycle_b(ctx, specs) -> tuple[float, object]:
        return 1, None

    g = Graph("test:cycle")
    a = g.rule(cycle_a)
    b = g.counter(cycle_b)
    b.attacks(a)
    a.attacks(b)
    with pytest.raises(Exception):
        new_moderator(g).review(Content(body="hello"), _cc())
    r = new_moderator(Graph("test:empty")).review(Content(body="hello"), _cc())
    assert r.action is Action.BLOCK and not r.allowed and r.verdict == -1
    g = Graph("test:flag")
    _verified(g).qualifier(0.6)
    r = new_moderator(g).review(Content(body="hello"), _cc(verified=True))
    assert r.action is Action.FLAG and not r.allowed


def test_review_news_defeat():
    g = Graph("test:news-defeat")
    verified = _verified(g)
    cb = ClassifierSpec(classifier=_MockClassifier({"hate_speech": 0.95}))
    hate = g.counter(contains_hate_speech).with_spec(_p("body", "body")).with_spec(cb)
    news = g.except_(is_news_context).with_spec(_p("channel-type", "channel", "type"))
    hate.attacks(verified)
    news.attacks(hate)
    cc = ContentContext(author=Author(verified=True), channel=Channel(type="news"))
    r = new_moderator(g).review(Content(body="news quote with hate speech"), cc)
    assert r.action is not Action.BLOCK


def test_review_spam_trusted_defeat():
    g = Graph("test:trusted-defeat")
    verified = _verified(g)
    cb = ClassifierSpec(classifier=_MockClassifier({"spam": 0.9}))
    spam = g.counter(contains_spam).with_spec(_p("body", "body")).with_spec(cb)
    trusted = g.except_(is_trusted_user).with_spec(_p("trust-score", "author", "trust_score")).with_spec(
        TrustScoreSpec(min_score=0.9))
    spam.attacks(verified)
    trusted.attacks(spam)
    cc = ContentContext(author=Author(verified=True, trust_score=0.95), channel=Channel())
    r = new_moderator(g).review(Content(body="looks like spam"), cc)
    assert r.action is not Action.BLOCK
