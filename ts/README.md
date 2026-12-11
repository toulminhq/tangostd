# tangostd — TypeScript

TypeScript port of the [tangostd](../README.md) TANGO standard function packages: rule and do functions called from TANGO business documents, on the [toulmin](https://github.com/toulminhq/toulmin) TypeScript engine. The Go module in `../go/` is the original. Registry names (`"F"`) and the kebab-case input/output names in each Usage are the same as Go, so a TANGO document runs unchanged on either language.

## Install

During development the package references the local toulmin port (`"toulmin": "file:../../toulmin/ts"`).

```bash
cd ts
npm install
npm test        # vitest
npm run build   # tsc → dist/ (build ../../toulmin/ts first: its dist/ supplies the "toulmin" types)
```

Each Go package is a subpath export: `tangostd/expression`, `tangostd/auth`, `tangostd/response`, …

## Usage

```typescript
import { newContext, InSpec, OutSpec } from "toulmin"
import { IsAtLeast } from "tangostd/expression"
import { HashPassword } from "tangostd/auth"

const ctx = newContext()
ctx.set("user", { age: 20 })
const [verdict, fact] = IsAtLeast(ctx, [
  new InSpec({ name: "value", path: ["user", "age"] }),
  new InSpec({ name: "target", value: 19 }),
])

HashPassword(ctx, [
  new InSpec({ name: "password", value: "secret" }),
  new OutSpec({ name: "hashed-password", path: ["user", "password-hash"] }),
])
```

Function contract, same as Go:

| Kind | Signature |
|---|---|
| rule | `(ctx: Context, specs: Specs) => [number, unknown]` — judges only |
| do | `(ctx: Context, specs: Specs) => void \| Promise<void>` — throws on failure (`ServiceError` from `tangostd/errors` when it carries an HTTP status) |

Every package exports `Funcs: Registry` (`{ fn, kind, usage }`), checked by toulmin's `registryCheck` in each package's tests.

## Differences from Go

- A do **throws** instead of returning `error`. Dos doing network or file I/O (S3, SMTP, Google, JWT via `jose`, image via `sharp`) are `async` and return a Promise.
- `FuncEntry` has a `kind` field (`FuncKind.Rule` / `FuncKind.Do`), since TS has no runtime signature. `registryCheck` scans the package's `.ts` sources.
- Numbers: TS cannot tell `int64` from `float64` at runtime. An integer-valued `number` is treated as `int64`, others as `float64`; `float64` inputs accept any number. Ids above 2^53 need `bigint` or strings.
- Go nil is `null`; `optArg` returns `null` where Go returns the zero value.
- `[]byte` is `Uint8Array`, `time.Time` is `Date`, `map[string]any` is a plain object; struct fields and methods are camelCase (`ctx` paths into class instances still match Go field names case-insensitively, as in Go's toulmin).
- Go constructors `NewX` are `newX`; `Init`/`Configure` are `init`/`configure`; package `errors.New` is `newError`.
- Error message texts follow Go where tests check them; some `%T`/`%q` renderings differ.

## Not ported

- `pgtypex` — pgx `pgtype` value conversions (Go/pgx-bound).
- `authz.Check` — needs OPA/rego; no faithful JS equivalent. `authz.init`/`ownerships` are ported.
- `mail.SendTemplateEmail`, `SendAccountMail`, `SendSecurityNotice` — depend on Go `text/template`/`html/template`.
- net/http middleware: `policy.Guard`, `moderate.Guard`/`ExtractFunc`, `feature.Inject`/`Require`/`ActiveFeatures`.
- gin cookie helpers in `auth`.
- `redact.ReplaceAttr` (a `log/slog` hook); `Redacted` and `DefaultKeys` are ported.
- `queue` traceparent helpers (need `@opentelemetry/core`).

## License

MIT — see [LICENSE](LICENSE).
