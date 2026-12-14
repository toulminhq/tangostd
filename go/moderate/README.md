# moderate

**Stop nesting if-else for content moderation. Declare rules, exceptions, and context.**

Content moderation framework built on toulmin defeats graph. Hate speech, spam, NSFW detection as rebuttals. News context, education, trusted users as defeaters. AI classifiers plug in via spec. Audit trail is built-in. Framework independent (net/http).

## Combining results in Go

The lowest verdict among active warrants determines the outcome. An empty result denies the request. Traced evaluations include all returned warrants. The engine omits inactive warrants, so registering independent positive rules does not require every condition to hold. For mandatory conditions, use a single warrant that checks them together or separate checks that must each pass.

## Install

```go
import "github.com/toulminhq/tangostd/go/moderate"
```

## Quick Start

```go
classifier := myClassifier{}

g := toulmin.NewGraph("post:publish")
verified := g.Rule(moderate.IsVerifiedUser).
    With(toulmin.InSpec{Name: "verified", Path: []string{"author", "Verified"}})
hate := g.Counter(moderate.ContainsHateSpeech).
    With(toulmin.InSpec{Name: "body", Path: []string{"body"}}).
    With(&moderate.ClassifierSpec{Classifier: classifier})
news := g.Except(moderate.IsNewsContext).
    With(toulmin.InSpec{Name: "channel-type", Path: []string{"channel", "Type"}})
hate.Attacks(verified)
news.Attacks(hate)

mod := moderate.NewModerator(g)
result, _ := mod.Review(content, ctx)
// result.Action: "allow", "flag", or "block"
// result.Trace: full audit trail
```

## 3-Level Action

| Action | Verdict | HTTP |
|---|---|---|
| `allow` | > 0.3 | 200 (next) |
| `flag` | 0 < v <= 0.3 | 202 (manual review) |
| `block` | <= 0 | 403 |

## Rules

Every rule has the signature `func(toulmin.Context, toulmin.Backing) (float64, any)`: +1 when it holds, -1 otherwise; the evidence is nil or the input error (the classifier rules give the score). Rules read named inputs (`toulmin.InSpec`), not fixed ctx keys — the caller binds each input to a ctx path or a literal.

| Rule | Inputs (`in:`) | +1 when |
|---|---|---|
| `IsVerifiedUser` | `verified: bool` (optional) | verified is true |
| `IsTrustedUser` | `trust-score: float64`, `min-score: float64` | trust-score >= min-score |
| `ContainsHateSpeech` | `body: string`, `classifier: Classifier` | AI score > 0.8 |
| `ContainsSpam` | `body: string`, `classifier: Classifier` | AI score > 0.7 |
| `ContainsNSFW` | `body: string`, `classifier: Classifier` | AI score > 0.8 |
| `IsNewsContext` | `channel-type: string` | channel-type is "news" |
| `IsEducational` | `channel-type: string` | channel-type is "education" |
| `IsAdultChannel` | `age-gated: bool` (optional) | age-gated is true |
| `HasMinPosts` | `post-count: int64`, `min-posts: int64` | post-count >= min-posts |

The criteria `classifier`, `min-score` and `min-posts` may instead come as the typed Spec `*ClassifierSpec`, `*TrustScoreSpec` or `*MinPostsSpec` (TANGO 기준 clause or Go `.With`); the rule finds it by type among the InSpecs and it wins over the named input. The numeric inputs accept int64, int or float64.

`Moderator.Review` puts the content into the ctx under the keys `body`, `mediaURLs`, `contentType`, `contentMetadata`, `author` (`*Author`), `channel` (`*Channel`), `metadata`. Bind the inputs to them:

| Input | Path |
|---|---|
| `body` | `body` |
| `verified`, `trust-score`, `post-count` | `author` → `Verified`, `TrustScore`, `PostCount` |
| `channel-type`, `age-gated` | `channel` → `Type`, `AgeGated` |

```go
g.Except(moderate.IsTrustedUser).
    With(toulmin.InSpec{Name: "trust-score", Path: []string{"author", "TrustScore"}}).
    With(&moderate.TrustScoreSpec{MinScore: 0.9})
g.Rule(moderate.HasMinPosts).
    With(toulmin.InSpec{Name: "post-count", Path: []string{"author", "PostCount"}}).
    With(toulmin.InSpec{Name: "min-posts", Value: int64(10)})
```

All rules above are registered in `Funcs` (a `toulmin.Registry`, keyed by function name) for TANGO documents.

### Spec Types

```go
type ClassifierSpec struct {
    Classifier Classifier // AI classifier implementation
}

type TrustScoreSpec struct {
    MinScore float64 // minimum trust score threshold
}

type MinPostsSpec struct {
    MinPosts int // minimum number of posts required
}
```

## Classifier Interface

```go
type Classifier interface {
    Predict(text string, category string) float64
}
```

Plug in any AI model, LLM, keyword matcher, or external API.

## Middleware (net/http)

```go
mux.Handle("/posts", moderate.Guard(mod, extractPost)(handler))
// Block → 403, Flag → 202, Allow → next
```

## Web Framework Integration

```go
// Gin
r.POST("/posts", func(c *gin.Context) {
    content, ctx := extractPostFromGin(c)
    result, _ := mod.Review(content, ctx)
    switch result.Action {
    case moderate.ActionBlock:
        c.AbortWithStatusJSON(403, gin.H{"error": "blocked"})
    case moderate.ActionFlag:
        c.AbortWithStatusJSON(202, gin.H{"status": "flagged"})
    default:
        c.Next()
    }
})

// Chi
r.Use(moderate.Guard(mod, extractPost))

// Echo
e.Use(echo.WrapMiddleware(moderate.Guard(mod, extractPost)))
```
