# feature

**Stop nesting if-else for feature flags. Declare conditions, exceptions, and rollouts.**

Feature flag framework built on toulmin defeats graph. Toggle, percentage rollout, regional targeting, exception handling — all declarative. No SaaS dependency. Framework independent (net/http).

## Combining results in Go

The lowest verdict among active warrants determines the outcome. An empty result denies the request. Traced evaluations include all returned warrants. The engine omits inactive warrants, so registering independent positive rules does not require every condition to hold. For mandatory conditions, use a single warrant that checks them together or separate checks that must each pass.

## Install

```go
import "github.com/toulminhq/tangostd/go/feature"
```

## Quick Start

```go
attr := func(name, key string) toulmin.InSpec {
    return toulmin.InSpec{Name: name, Path: []string{"attributes", key}}
}

g := toulmin.NewGraph("feature:dark-mode")
beta := g.Rule(feature.IsBetaUser).With(attr("beta", "beta"))
legacy := g.Counter(feature.IsLegacyBrowser).With(attr("legacy-browser", "legacy_browser"))
internal := g.Except(feature.IsInternalStaff).With(attr("internal", "internal"))
legacy.Attacks(beta)
internal.Attacks(legacy)

flags := feature.NewFlags()
flags.Register("dark-mode", g)

enabled, _ := flags.IsEnabled("dark-mode", uctx)
result, _ := flags.EvaluateTrace("dark-mode", uctx)
active, _ := flags.List(uctx)
```

## Rules

Every rule has the signature `func(toulmin.Context, toulmin.Backing) (float64, any)`: +1 when it holds, -1 otherwise; the evidence is nil or the input error. Rules read named inputs (`toulmin.InSpec`), not fixed ctx keys — the caller binds each input to a ctx path or a literal.

| Rule | Inputs (`in:`) | +1 when |
|---|---|---|
| `IsBetaUser` | `beta: bool` (optional) | beta is true |
| `IsInternalStaff` | `internal: bool` (optional) | internal is true |
| `IsLegacyBrowser` | `legacy-browser: bool` (optional) | legacy-browser is true |
| `IsRegion` | `user-region: string`, `region: string` | user-region == region |
| `HasAttribute` | `attributes: map[string]any`, `key: string`, `value: any` | attributes has key and attributes[key] == value (same comparable type; slices and maps never match) |
| `IsUserInPercentage` | `user-id: string`, `percentage: float64` | deterministic hash of user-id < percentage (e.g. 0.3 = 30%) |

The criteria `region`, `key`/`value` and `percentage` may instead come as the typed Spec `*RegionSpec`, `*AttributeSpec` or `*PercentageSpec` (TANGO 기준 clause or Go `.With`); the rule finds it by type among the InSpecs and it wins over the named input. `percentage` accepts float64 or int64.

`Flags` puts the user context into the ctx under the keys `featureName`, `user`, `id`, `region`, `attributes`. Bind the inputs to them:

```go
g.Rule(feature.IsRegion).
    With(toulmin.InSpec{Name: "user-region", Path: []string{"region"}}).
    With(&feature.RegionSpec{Region: "KR"})
g.Rule(feature.IsUserInPercentage).
    With(toulmin.InSpec{Name: "user-id", Path: []string{"id"}}).
    With(toulmin.InSpec{Name: "percentage", Value: 0.3})
g.Rule(feature.HasAttribute).
    With(toulmin.InSpec{Name: "attributes", Path: []string{"attributes"}}).
    With(&feature.AttributeSpec{Key: "plan", Value: "pro"})
```

All rules above are registered in `Funcs` (a `toulmin.Registry`, keyed by function name) for TANGO documents.

### Spec Types

```go
type RegionSpec struct {
    Region string // target region code ("KR", "US", etc.)
}

type AttributeSpec struct {
    Key   string // attribute key
    Value any    // attribute value to match
}

type PercentageSpec struct {
    Percentage float64 // rollout percentage (0.0 ~ 1.0)
}
```

## Flags

```go
flags.IsEnabled(name, uctx)           // bool
flags.EvaluateTrace(name, uctx)       // FeatureResult with trace
flags.List(uctx)                       // all enabled feature names
```

## Middleware (net/http)

```go
// Require — returns 404 if feature is disabled
mux.Handle("/v2/checkout", feature.Require(flags, "new-checkout", buildCtx)(handler))

// Inject — stores enabled features in request context
mux.Handle("/", feature.Inject(flags, buildCtx)(handler))

// Retrieve injected features
active := feature.ActiveFeatures(r)
```

## Web Framework Integration

```go
// Gin
r.GET("/v2/checkout", func(c *gin.Context) {
    uctx := buildCtxFromGin(c)
    enabled, _ := flags.IsEnabled("new-checkout", uctx)
    if !enabled {
        c.AbortWithStatus(404)
        return
    }
    c.Next()
})

// Chi
r.Use(feature.Require(flags, "new-checkout", buildCtx))

// Echo
e.Use(echo.WrapMiddleware(feature.Require(flags, "new-checkout", buildCtx)))
```

## Deterministic Rollout

`IsUserInPercentage` uses FNV-1a hash — same user always gets the same result. No randomness.
