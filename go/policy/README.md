# policy

**Stop nesting if-else for access control. Declare rules and relationships.**

Policy judgment built on toulmin defeats graph. Authentication, authorization, IP blocking, rate limiting — all as declarative rule relationships. Framework independent (net/http).

User is `any` — the framework does not impose a concrete User type. Field access is done via `RequestContext` fields.

## Combining results in Go

The lowest verdict among active warrants determines the outcome. An empty result denies the request. Traced evaluations include all returned warrants. The engine omits inactive warrants, so registering independent positive rules does not require every condition to hold. For mandatory conditions, use a single warrant that checks them together or separate checks that must each pass.

## Install

```go
import "github.com/toulminhq/tangostd/go/policy"
```

## Quick Start

```go
// in binds a rule input to a ctx key filled by Guard (see "Context keys").
in := func(name, key string) toulmin.InSpec {
    return toulmin.InSpec{Name: name, Path: []string{key}}
}

g := toulmin.NewGraph("admin:users")
admin := g.Rule(policy.IsInRole).With(&policy.RoleSpec{Role: "admin"}).
    With(in("user", "user")).With(in("user-role", "role"))
blocked := g.Counter(policy.IsIPInList).With(&policy.IPListSpec{Purpose: "blocklist"}).
    With(in("client-ip", "clientIP"))
allowed := g.Except(policy.IsIPInList).With(&policy.IPListSpec{Purpose: "whitelist"}).
    With(in("client-ip", "clientIP"))
blocked.Attacks(admin)
allowed.Attacks(blocked)

mux := http.NewServeMux()
mux.Handle("/admin/users", policy.Guard(g, buildCtx)(adminHandler))
```

## Rules

`func(ctx toulmin.Context, backing toulmin.Backing) (float64, any)` — +1 holds, -1 does not; evidence is nil or the input error. Rules read no fixed ctx keys: every runtime fact is a named input (`toulmin.InSpec`, a ctx path or a literal). A criterion input can also come as its typed Spec (TANGO criterion clause or Go `.With`), found by type in the backing; the typed Spec wins.

| Rule | Inputs (`in:`) | Typed Spec | +1 when |
|---|---|---|---|
| `IsAuthenticated` | `user: any` | — | user is present and non-nil (a typed nil pointer or map counts as nil) |
| `IsInRole` | `user: any`, `user-role: any`, `role: any` | `*RoleSpec` for `role` | user present and user-role == role (by value) |
| `IsOwner` | `user: any`, `user-id: any`, `resource-owner: any` | `*OwnerSpec` (accepted, no criterion) | user present and user-id == resource-owner (by value) |
| `IsIPInList` | `list: []string`, `client-ip: string` | `*IPListSpec` for `list` | client-ip is in list (compared as IP addresses: `::ffff:10.0.0.1` is `10.0.0.1`; empty never matches) |
| `IsRateLimited` | `rate-limiter: RateLimiter`, `client-ip: string` | — | rate-limiter reports client-ip as limited |
| `HasHeader` | `header: string`, `headers: map[string]string` | `*HeaderSpec` for `header` | headers[header] is non-empty |

`user`, `headers` and `rate-limiter` are optional (missing → -1, or no headers); the others are required, and a missing or mistyped input gives -1 with the error as evidence. `Funcs` (`toulmin.Registry`) lists every rule above by Go function name with this Usage for TANGO documents.

Value comparison (`IsOwner`, `IsInRole`): the compared inputs are `any` — a string, `json.Number`, integer or float — and equal by value whatever the Go type: `int64(5)`, `"5"` and `json.Number("5")` are the same; `"05"`, `"5.0"` and `json.Number("5e0")` are not `5` (strings are not trimmed or parsed). A nil or empty value never matches (-1, evidence nil); any other type (bool, struct, slice, …) is a mistyped input.

### Context keys

`Guard` and `GuardDebug` fill the ctx from `RequestContext` under these keys; bind rule inputs to them with `toulmin.InSpec{Name: ..., Path: []string{key}}`.

| Key | RequestContext field |
|---|---|
| `user` | `User` |
| `role` | `Role` |
| `userID` | `UserID` |
| `resourceOwner` | `ResourceOwner` |
| `resourceOwnerID` | `ResourceOwnerID` |
| `clientIP` | `ClientIP` |
| `ipBlocked` | `IPBlocked` |
| `headers` | `Headers` |
| `rateLimiter` | `RateLimiter` |
| `metadata` | `Metadata` |

### Spec Types

All spec types implement `SpecName() string` and `Validate() error`. Func fields are forbidden.

```go
type RoleSpec struct {
    Role string
}

type OwnerSpec struct{}

type IPListSpec struct {
    Purpose string  // "blocklist", "whitelist"
    List    []string
}

type HeaderSpec struct {
    Header string
}
```

## Guard vs GuardDebug

| | Guard | GuardDebug |
|---|---|---|
| Evaluation | `Evaluate(ctx)` | `Evaluate(ctx, EvalOption{Trace: true})` |
| Headers | None | `X-Policy-Verdict`, `X-Policy-Trace` |
| 403 body | `{"error":"forbidden"}` | `{"error":"forbidden","trace":"..."}` |
| Signature | `func(http.Handler) http.Handler` | `func(http.Handler) http.Handler` |

Both deny when `verdict <= 0`.

## ContextFunc

```go
func buildCtx(r *http.Request) *policy.RequestContext {
    user := getUserFromJWT(r)
    return &policy.RequestContext{
        User:          user,              // your domain User type
        Role:          user.Role,         // extracted role string
        UserID:        user.ID,           // extracted user ID
        ResourceOwner: getOwnerID(r),     // resource owner ID
        ClientIP:      r.RemoteAddr,
        IPBlocked:     isBlocked(r.RemoteAddr),
        Headers:       extractHeaders(r),
    }
}
```

## Web Framework Integration

```go
// net/http
mux.Handle("/admin", policy.Guard(g, buildCtx)(handler))

// Gin
r.GET("/admin", func(c *gin.Context) {
    rc := buildCtxFromGin(c)
    ctx := toulmin.NewContext()
    ctx.Set("user", rc.User)          // the keys your rules' InSpecs point at
    ctx.Set("role", rc.Role)
    results, err := g.Evaluate(ctx)
    if err != nil || len(results) != 1 || results[0].Verdict <= 0 {
        c.AbortWithStatusJSON(403, gin.H{"error": "forbidden"})
        return
    }
    c.Next()
})

// Chi
r.Use(policy.Guard(g, buildCtx))

// Echo
e.Use(echo.WrapMiddleware(policy.Guard(g, buildCtx)))
```
