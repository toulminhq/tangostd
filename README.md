# tangostd

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow)](https://opensource.org/licenses/MIT)

[한국어](README.ko.md)

The TANGO standard function packages. Rule and do functions called from TANGO business documents, plus their Go APIs, built on the [toulmin](https://github.com/toulminhq/toulmin) engine. The engine core (the `toulmin` package) stays in the toulmin repository.

- Module: `github.com/toulminhq/tangostd/go`
- Go packages live directly under the `go/` folder, e.g. `github.com/toulminhq/tangostd/go/expression`. Native ports live in `ts/`, `py/`, `c/` and `rust/`. Their READMEs describe runtime dependencies.
- Moved from toulmin `go/pkg/` (commit `10d098f`).

TANGO documents use `tangostd/<package>`. The Go generator maps this to `github.com/toulminhq/<module>/go/<package>` using the table below. Go source analysis lives in the separate `tangoast/go` library.

| Go module | Packages |
|---|---|
| tangostd | expression, diagnostic, text, errors, image |
| tangoast | source |
| tangomodel | file, storage, session, cache, pgtypex |
| tangoauth | auth, authz, mfa, crypto, redact |
| tangoweb | response, client, pagination |
| tangobiz | approve, moderate, price, policy, state, feature |
| tangoinfra | google, mail, queue, config |

## Go quick start

Use Go 1.27.5 in a fresh parent directory. The workspace selects the local engine.

```sh
git clone https://github.com/toulminhq/toulmin.git
git clone https://github.com/toulminhq/tangostd.git
go work init ./toulmin/go ./tangostd/go
cd tangostd/go
go test ./expression -run '^TestIsGreaterThan$'
```

Run this example in the same module.

```go
package main

import (
    "fmt"
    "github.com/toulminhq/tangostd/go/expression"
    "github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func main() {
    verdict, _ := expression.IsGreaterThan(toulmin.NewContext(), toulmin.Backing{
        toulmin.InSpec{Name: "value", Value: int64(701)},
        toulmin.InSpec{Name: "target", Value: int64(700)},
    })
    fmt.Println(verdict) // 1
}
```

## Function Contract

Every rule and do function in the packages below follows this contract. New functions do too.

| Kind | Signature | What it does |
|---|---|---|
| rule | `func(ctx toulmin.Context, backing toulmin.Backing) (float64, any)` | Judges only. Reads the context, never writes it. The verdict is in [-1, 1] (positive = holds); the second value is the evidence |
| do | `func(ctx toulmin.Context, backing toulmin.Backing) error` | Executes. Writes only its declared outputs to the context. Failure is an `error` |

- **Input**: required via `toulmin.Arg[T](ctx, backing, "name")` (missing, absent path, unresolved `CtxRef` or nil is an error), optional via `toulmin.OptArg[T]` (missing or nil is the zero value). A required input for which nil is a meaningful value (comparison operands such as `expression.Equals`, `IsEmpty`) is read with `Backing.Get`. Values arrive as `InSpec{Name, Value}`; context references (`InSpec{Path}`, or `toulmin.CtxRef{Path}` anywhere inside a value) are resolved at read time.
- **Output**: `backing.Set(ctx, "name", v)`. The actual context path is decided by the caller's `OutSpec{Name, Path}`.
- **No hard-coded context keys.** All inputs and outputs go through backing. The only exception is the `response` package writing to `"response"` (`response.CtxKey`).
- **Registration**: one `var Funcs = toulmin.Registry{"F": {Fn: F, Usage: …}}` per package (R1, R3). Every exported rule and do must be in `Funcs`, and only what is in `Funcs` is callable from TANGO (R2, checked by `Registry.Check`).
- **Usage**: YAML `in:`/`out:` mapping names to Go types. Names are lower-case kebab-case (`password-hash`). A single `"*": any` (`toulmin.WildcardName`) under `in:` accepts any input name.
- **No value-returning `(any, error)` functions.** Results are emitted as do outputs. Rules are `(float64, any)`.

## Go packages and native ports

The Go generator routes domain functions to the repositories in the table above. Native ports have separate package inventories.

[expression](go/expression/README.md) · [diagnostic](go/diagnostic/funcs.go) · [errors](go/errors/README.md) · [image](go/image/README.md) · [text](go/text/README.md)

[C](c/README.md) · [Python](py/README.md) · [Rust](rust/README.md) · [TypeScript](ts/README.md) · [TANGO](tango/stddemo/)

The Go packages do not access databases directly. The caller supplies data through its model.

## Contributors

[Park Jun Woo](https://github.com/park-jun-woo) leads design and development. [OpenAI Codex](https://github.com/codex) and Claude contributed to the implementation and documentation.

## License

[MIT](LICENSE) · [NOTICE](NOTICE) · [Python notices](py/NOTICE)
