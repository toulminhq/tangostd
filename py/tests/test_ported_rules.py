import shutil
import pytest
from toulmin import MapContext, Specs, InSpec, EvalResult
from tangostd import authz, expression
from tangostd._verdict import minimum


def inputs(**kwargs):
    return Specs(InSpec(k, value=v) for k, v in kwargs.items())


def test_collection_questions():
    c = MapContext()
    assert (
        expression.has_duplicates(c, inputs(list=["a", "a", "b", "b"]))[1].actual == "a"
    )
    assert isinstance(
        expression.has_duplicates(c, inputs(list=["a", "a", 0]))[1], TypeError
    )
    assert expression.has_key(c, inputs(value={"x": None}, key="x"))[0] == 1
    assert expression.count_exceeds(c, inputs(value=[1, 2], max=2))[0] == -1
    assert expression.matches_pattern(c, inputs(value="ax", pattern="x$")) == (1, "ax")
    seen = []
    expression.each(
        c, inputs(items=[2, 1], do=lambda ctx, b: seen.append(b.get(ctx, "item")[0]))
    )
    assert seen == [2, 1]
    assert minimum(
        [EvalResult(verdict=0.8, trace=[1]), EvalResult(verdict=0, trace=[2])]
    ) == (0, [1, 2])


@pytest.mark.skipif(not shutil.which("opa"), reason="requires OPA v1 CLI")
def test_policy(tmp_path, monkeypatch):
    from tangostd.authz.init import _state

    monkeypatch.delenv("DISABLE_AUTHZ", raising=False)
    monkeypatch.setitem(_state, "policy", "")
    monkeypatch.setitem(_state, "ownerships", None)
    policy = tmp_path / "policy.rego"
    policy.write_text(
        'package authz\nallow if { input.action == "read"; data.owners.doc["1"] == input.claims.id }'
    )
    authz.init(str(policy), None)
    for action, expected in [("read", 1), ("write", -1)]:
        values = inputs(
            action=action, resource="doc", owners={"doc": {"1": 5}}, claim={"id": 5}
        )
        assert authz.check(MapContext(), values)[0] == expected
