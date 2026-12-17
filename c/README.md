# tangostd (C)

This is the C port of the Go `tangostd` packages, at version 0.10.0. It runs on the toulmin/c engine (`../../toulmin/c`).
Registered names, Usage text and kebab-case input/output names are the same as in Go, so a TANGO document calls the same functions whichever language runs it.

## Install

You need a C11 compiler, make, OpenSSL libcrypto and libxcrypt (`libcrypt`).
The build looks for toulmin/c at the local path `../../toulmin/c`; set `TOULMIN=<path>` to point elsewhere.

```sh
make            # libtangostd.a (also builds toulmin/c's libtoulmin.a)
make test       # one test program per package, build/test_<pkg>
make install PREFIX=/usr/local   # installs headers, libtangostd.a and tangostd.pc
```

Install toulmin/c first (`make -C ../../toulmin/c install`). After that, pkg-config gives the flags:

```sh
cc app.c $(pkg-config --cflags --libs tangostd)
```

## Usage

Each package has a header `include/tangostd/<pkg>.h`. Each rule/do function is `tangostd_<pkg>_<snake_case name>`, and each registry is `tangostd_<pkg>_funcs`.

```c
#include <tangostd/auth.h>

toulmin_context *ctx = toulmin_map_context_create();
toulmin_map_context_set_value_destructor(ctx, toulmin_value_release);
const char *out_path[] = {"hash"};
toulmin_spec *specs[] = {
    toulmin_in_spec_value("password", toulmin_value_string("s3cret")),
    toulmin_out_spec("hashed-password", out_path, 1),
};
toulmin_error *err = tangostd_auth_hash_password(ctx, specs, 2, NULL);
/* on success, ctx->get(ctx, "hash") holds the bcrypt hash (borrowed) */
```

Memory ownership follows toulmin/c:
- **Values** are reference-counted; "steals" in a header means the function takes over the caller's reference.
- **Errors** are freed by the caller with `toulmin_error_free`.
- **Results and machine objects** are freed with the `_free` / `_clear` function each package provides.
- **Evidence:** a graph holding evidence returned by a rule needs `toulmin_graph_set_evidence_destructor(g, toulmin_value_release)`.

## Libraries

| Library | Used by | Why |
|---|---|---|
| OpenSSL libcrypto | auth, crypto, mfa | HMAC-SHA1/SHA256, SHA-256, AES-GCM, secure random numbers and constant-time comparison. The most widely used crypto library, and installed. |
| libxcrypt (`-lcrypt`) | auth | bcrypt (`$2a$`/`$2b$`), the equivalent of Go `golang.org/x/crypto/bcrypt`. It is glibc's standard crypt implementation. |

JWT, TOTP, base32, base64, JSON and URL escaping are implemented inside the library so their output and error messages match Go.

## Differences from Go

The port follows C conventions and does not add an abstraction layer to hide the gaps with Go. The main differences:

- **Values:**
  - Go `any` is `toulmin_value`. Go structs and interfaces are PTR values with a type tag, which follows Go's `%T` (e.g. `"*approve.Budget"`).
  - There is no typed nil: a nil map/slice is either plain nil or an empty value.
  - Context paths only step into maps. For that reason structs that are walked by path (moderate's author/channel, etc.) are stored as maps.
- **Numbers:** Go `int`/`int64` are both `int64_t`. Times are Unix nanoseconds (`int64_t`), and durations are nanoseconds too.
- **Errors:** `errors.As` is `toulmin_error_as` (compares type tags), and sentinel errors are matched by type tag too.
  - New messages exist only for C failures Go doesn't have (allocation, OpenSSL).
- **Panics:** `config.MustGet` writes to stderr and calls `abort()`, which cannot be recovered. Cases where Go would panic on nil input are treated as empty values or return an error.
- **Options and closures:** Go functional options are a config struct (queue `PublishTx`), and Go interfaces are a struct of function pointers plus `self` (cache, session, file, queue backend, moderate Classifier, google HTTP client).
- **Strings and text:**
  - Most inputs are read as C strings, so bytes after an embedded NUL are lost.
  - Whitespace trimming and case handling are ASCII-only in some packages (mfa, google).
  - Unicode case folding in expression and redact uses the glibc C.UTF-8 locale.
- **Pointer comparison:** in expression, pointer values compare by type tag, not by address.
- **file:**
  - Go `os.Root` is replaced by Linux `openat2(RESOLVE_BENEATH)`, so it only works on Linux.
  - Upload/Download take byte buffers instead of streams.
  - Error messages are in the C form (`op path: strerror`).
- **google:** there is no default HTTP client. If `tangostd_google_init` is not called, the call fails with "no HTTP client".
- **JSON:** data after the value is an error, and numbers are int64 or double.
- **Pagination:** C has no generics, so `Page`/`Cursor` items are `toulmin_value` lists.
- **redact:** `ReplaceAttr` is not an slog closure. It is a function that takes a (key, value) pair.

## C adapters

- `expression.Each` accepts a pointer to a `toulmin_func_entry` tagged `toulmin.FuncEntry`. It runs the action in an isolated context for each item. `MatchesPattern` accepts POSIX extended expressions. Go-specific regular expression syntax may differ.
- `authz.Check` accepts a trusted host rule as a borrowed `toulmin_func_entry *` in `user_data`. After validating action, resource, optional resource-id and owners, it passes the original context and specs to the rule with NULL user data. Only success with exactly +1 and no error evidence grants access. Evidence must be a transferred `toulmin_value *` or NULL. Missing or invalid policies deny. The development bypass `DISABLE_AUTHZ=1` skips validation and the policy. For generated C, the trusted host can install its entry with `ctx->set(ctx, "tangostd/authz", toulmin_value_ptr("tangostd/authz", &policy, NULL))`. Keep the entry alive for the context lifetime and keep the binding under host control.
- `storage` and `mail` take a `tangostd_storage_transport` or `tangostd_mail_transport` as user_data. The host handles S3 requests, signing and SMTP. The mail template subset handles dot and field substitutions. Account and security notifications preserve the Go best-effort delivery policy.
- `image` loads `libgd.so.3` for PNG, GIF and JPEG input. It bounds the image size before decoding and center-crops with GD resampling. Output pixels can differ from Go Lanczos.
- `text.GenerateSlug` uses iconv transliteration. `SanitizeHTML` preserves a conservative formatting subset and strips attributes.
- Workflow examples live in [tangobiz/tango](../../tangobiz/tango/bizdemo). The C registry exposes individual rules and discount operations. Applied discounts borrow their DiscountSpec pointers.

## Other Go helpers outside the callable registries

| Package | Not ported | Why |
|---|---|---|
| authz | Init, Ownerships, OwnershipMapping | The host supplies the authorization rule. |
| pgtypex | whole package | pgx/oapi type conversion |
| policy | Guard, GuardDebug, ContextFunc, RequestContext | net/http |
| feature | ActiveFeatures, Inject, Require, ContextFunc | net/http |
| moderate | Guard, ExtractFunc | net/http |
| auth | cookie helpers (CookieAttrs, Set/ClearAuthCookies, Extract*FromCookie) | net/http |
| file | NewS3File and the S3 methods | AWS SDK |
| queue | Start/Starter, traceparent propagation | Go context cancellation and goroutines; otel |
| mfa | newGCM (as a standalone function) | C has no AEAD object; it is a static function inside encryption |
