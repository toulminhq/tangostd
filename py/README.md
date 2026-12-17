# tangostd — Python

Python port of the tangostd standard function packages (`../go`), built on the
[toulmin](https://github.com/park-jun-woo/toulmin) Python engine. Version 0.10.0.

## Install

During development tangostd refers to the local toulmin port (`../../toulmin/py`).

```sh
pip install -e ../../toulmin/py -e .
```

The tests need no install: `pyproject.toml` puts `src` and the local toulmin
source on the path.

```sh
python -m pytest -q
```

## Workflows

Use the shared [TANGO examples](https://github.com/toulminhq/tangobiz/tree/main/tango/bizdemo) for business decisions.
Each case has a single conclusion. Price calculations use CalculateDiscount,
SumDiscounts and CapDiscount. ClassificationExceeds takes category and threshold.
Session Get returns found and value together.

## Usage

Each Go package is a module of the same name (`tangostd.expression`,
`tangostd.auth`, …). Rules and dos take `(ctx, specs)` like in Go. Their Python
names are the snake_case of the Go names, and each module's `Funcs` registry keeps
the Go names and Usage strings, so TANGO documents call the same names.

```python
from toulmin import InSpec, MapContext, OutSpec, Specs
from tangostd import expression, text

ctx = MapContext()
verdict, _ = expression.is_empty(ctx, Specs([InSpec("value", value="")]))   # 1.0 with a Fact as evidence

text.generate_slug(ctx, Specs([InSpec("text", value="Hello World"), OutSpec("slug", ["slug"])]))
ctx.get("slug")  # "hello-world"

expression.Funcs["IsEmpty"].fn is expression.is_empty  # True
```

## Differences from Go

- Errors are raised as exceptions. Dos return `None`; rules return `(verdict, evidence)` and still give input errors as evidence.
- Python has no typed nil, so only `None` counts as nil. `json.Number` maps to `str`; every Go integer type maps to `int`.
- Struct fields are snake_case. Context paths that step into objects must use the Python attribute names.
- Go `context.Context` has no counterpart. Models and backends take no context argument. `queue.start` takes a `threading.Event`, and `queue.with_tx` wraps a toulmin context.
- `mail` templates use Jinja2 syntax (`{{ name }}`), not Go template syntax (`{{.name}}`).
- Usage strings keep the Go type names (`int64`, `time.Time`, …). The matching Python types are `int`, `datetime` and so on.

`authz.Check` calls the trusted rule registered through `authz.init(rule, ownerships)` with the original context and specs. Only +1 without error allows access. `MatchesPattern` uses google-re2.

## Not ported

- `pgtypex`: pgx value conversion helpers for generated Go code. It has no rule or do.
- net/http and gin parts:
  - `policy.Guard`, `GuardDebug`, `ContextFunc` and `RequestContext`.
  - `feature.Inject`, `Require` and `ActiveFeatures`.
  - `moderate.Guard` and `ExtractFunc`.
  - The auth cookie helpers.

## License

MIT — see [`LICENSE`](LICENSE) and [`NOTICE`](NOTICE).
