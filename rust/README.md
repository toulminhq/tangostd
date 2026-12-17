# tangostd — Rust

A Rust port of the tangostd standard function packages (`../go`), built on the
[toulmin](https://github.com/toulminhq/toulmin) Rust engine. Version 0.10.0.

## Install

During development, tangostd uses the local toulmin port (`../../toulmin/rust`) as a path dependency.

```toml
[dependencies]
tangostd = { path = "../tangostd/rust" }
toulmin = { path = "../toulmin/rust" }
```

To run the tests:

```sh
cargo test
```

## Usage

Each Go package is a module with the same name (`tangostd::expression`, `tangostd::auth`, …). Rules and dos take `(ctx: &dyn Context, specs: &[Rc<dyn Spec>])`:

- A rule returns `Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>>`, which is the verdict and the evidence.
- A do returns `Result<(), Box<dyn Error>>`.

Function names are the snake_case of the Go names. Each module's `FUNCS` registry keeps the Go names and Usage strings, so TANGO documents call the same names. `FUNCS.check(dir)` checks that every public rule and do is registered, as Go's `Registry.Check` does.

```rust
use std::rc::Rc;
use toulmin::{Context, InSpec, MapContext, OutSpec, Spec};

let ctx = MapContext::new();
let specs: Vec<Rc<dyn Spec>> = vec![
    Rc::new(InSpec { name: "text".into(), value: Rc::new("Hello World".to_string()), ..Default::default() }),
    Rc::new(OutSpec { name: "slug".into(), path: vec!["slug".into()] }),
];
tangostd::text::generate_slug(&ctx, &specs).unwrap();
assert_eq!(ctx.get("slug").unwrap().downcast_ref::<String>().unwrap(), "hello-world");

let value: Vec<Rc<dyn Spec>> =
    vec![Rc::new(InSpec { name: "value".into(), value: Rc::new(String::new()), ..Default::default() })];
let (verdict, _evidence) = tangostd::expression::is_empty(&ctx, &value).unwrap();
assert_eq!(verdict, 1.0);
assert!(tangostd::expression::FUNCS.0.contains_key("IsEmpty"));
```

## Collection and policy rules

`expression` includes `CountExceeds`, `HasKey`, `HasDuplicates`, `MatchesPattern` and
the `Each` action. Invalid predicate inputs return −1 and an error as evidence.
Use Rust regex syntax for patterns. `Each` takes a `toulmin::DoFn` callback
and provides just the current `item` in a fresh context. The first callback
error stops iteration and includes the item index.

Each TANGO case evaluates a single claim. See the [shared workflows](../../tangobiz/tango/bizdemo)
for approvals, access, feature flags, state transitions, moderation and pricing.
Use `HasApprovalRole` with role `ceo` for overrides. `ClassificationExceeds`
takes the category and strict threshold. In pricing, `CalculateDiscount`
writes a map or a null item. `SumDiscounts` aggregates the items in order
and `CapDiscount` enforces the total limit and base price.

### Authorization

Call `authz::init(Some(host_rule), ownerships)` at startup with a trusted
`toulmin::RuleFn`. The caller provides the ownership lookup. After validating
`action`, `resource`, optional `resource-id` and `owners`, `authz::check` passes the
original context and specs to this function. Only an exact +1 without an
error authorizes. A returned error or an error in a `Box<dyn Error>` evidence
value denies. Missing initialization and invalid inputs also deny.
Passing `None` clears the previous rule and fails initialization unless
`DISABLE_AUTHZ=1`. This bypass skips validation and the host function.
With the bypass enabled a registered rule takes effect when checks resume.

## Value types

| Go | Rust |
|---|---|
| `nil` | `()` |
| `string` | `String` |
| `int`, `int64` | `i64`. Some context values follow Go `int` as `isize`, as each module's docs note |
| `float64` | `f64` |
| `map[string]any` | `HashMap<String, Rc<dyn Any>>` |
| `[]any` | `Vec<Rc<dyn Any>>` |
| `time.Time` | `std::time::SystemTime` |
| `error` | `Box<dyn Error>`. HTTP-meaningful errors are `errors::ServiceError` |

## Libraries

| Use | Crate |
|---|---|
| JWT (auth) | `jsonwebtoken` (pure-Rust crypto backend) |
| Password hash (auth) | `bcrypt` |
| HTTP client (google) | `ureq` (native-tls) |
| S3 (file, storage) | `rust-s3` (sync, native-tls) |
| SMTP (mail) | `lettre` |
| TOTP (mfa) | `totp-rs` |
| AES-GCM, SHA, HMAC (crypto, mfa, auth) | `aes-gcm`, `sha2`, `sha1`, `hmac` |
| HTML sanitize, slug (text) | `ammonia`, `slug` |
| Image (image) | `image` |
| JSON, random, encoding, logging | `serde_json`, `rand`, `base64`, `hex`, `log` |
| Regex (MatchesPattern and NoDB tests) | `regex` |

## Differences from Go

- Go `context.Context` has no counterpart. Models and backends take no context argument. `queue::start` takes a stop `Receiver<()>`.
- `mail` templates use `{name}` and `{a.b}`, with `{{` and `}}` for literal braces, instead of Go templates (`{{.name}}`). A missing key is an error, and every inserted value is HTML-escaped, which is less context-aware than `html/template`.
- toulmin Rust paths walk maps only, not struct fields. Paths that step into a value (`moderate`'s channel and user, for example) need that value as a `HashMap<String, Rc<dyn Any>>`.
- Rust has no typed nil, so only `()` counts as nil.
- `file`'s local backend checks for symlink escapes before use; Go's `os.Root` does this atomically. The S3 backend reads whole objects into memory.
- The `storage` credential chain checks, in order: environment keys, `AWS_PROFILE`, then the default profile. It does not look up instance metadata (IMDS).
- `google` uses a package-level `ureq` agent with a 5-second timeout. There is no `Init(*http.Client)`.
- `redact`'s slog `ReplaceAttr` takes a `(key, value)` form.
- `queue::Backend` has a default method, `as_starter()`, in place of Go's `b.(Starter)` type assertion.
- Usage strings keep the Go type names (`int64`, `time.Time`, …).

## Not ported

- `pgtypex`: pgx value conversion helpers for generated Go code. It has no rule or do.
- net/http and gin parts:
  - `policy`: `Guard`, `GuardDebug` and `ContextFunc`.
  - `feature`: `Inject`, `Require` and `ActiveFeatures`.
  - `moderate`: `Guard` and `ExtractFunc`.
  - `auth`: the cookie helpers and `CookieAttrs`.
- `queue`:
  - `WithTx`, and the transaction branch of `Publish`. Call `publish_tx` directly instead.
  - The OpenTelemetry traceparent helpers.

## License

MIT — see [`LICENSE`](LICENSE).
