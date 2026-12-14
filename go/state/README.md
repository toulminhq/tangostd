# state

**Stop scattering state guards in if-else. Declare transitions and exceptions.**

State transition framework built on toulmin defeats graph. Each transition is a graph, exceptions are defeat edges, Mermaid diagrams are auto-generated.

## Combining results in Go

The lowest verdict among active warrants determines the outcome. An empty result denies the request. Traced evaluations include all returned warrants. The engine omits inactive warrants, so registering independent positive rules does not require every condition to hold. For mandatory conditions, use a single warrant that checks them together or separate checks that must each pass.

## Install

```go
import "github.com/toulminhq/tangostd/go/state"
```

## Quick Start

```go
// in binds a rule input to a ctx key filled by Machine (see "Context keys").
in := func(name, key string) toulmin.InSpec {
    return toulmin.InSpec{Name: name, Path: []string{key}}
}

g := toulmin.NewGraph("proposal:accept")
current := g.Rule(state.IsCurrentState).
    With(in("from", "from")).With(in("current-state", "currentState"))
expired := g.Counter(state.IsExpired).With(&state.ExpirySpec{ExpiresAt: deadline})
override := g.Except(isAdminOverride)
expired.Attacks(current)
override.Attacks(expired)

m := state.NewMachine()
m.Add("pending", "accept", "accepted", g)

verdict, _ := m.Can(req, ctx)
// verdict > 0: transition allowed
// verdict <= 0: transition denied
```

## Rules

`func(ctx toulmin.Context, backing toulmin.Backing) (float64, any)` — +1 holds, -1 does not; evidence is nil or the input error. Rules read no fixed ctx keys: every runtime fact is a named input (`toulmin.InSpec`, a ctx path or a literal). A criterion input can also come as its typed Spec (TANGO criterion clause or Go `.With`), found by type in the backing; the typed Spec wins.

| Rule | Inputs (`in:`) | Typed Spec | +1 when |
|---|---|---|---|
| `IsCurrentState` | `from: any`, `current-state: any` | — | current-state == from (by value) |
| `IsOwner` | `user-id: any`, `resource-owner-id: any` | `*OwnerSpec` (accepted, no criterion) | user-id == resource-owner-id (by value) |
| `IsExpired` | `expires-at: time.Time` | `*ExpirySpec` for `expires-at` | now is after expires-at |

All inputs are required (without the typed Spec); a missing or mistyped input gives -1 with the error as evidence. `Funcs` (`toulmin.Registry`) lists every rule above by Go function name with this Usage for TANGO documents.

Value comparison (`IsOwner`, `IsCurrentState`): the compared inputs are `any` — a string, `json.Number`, integer or float — and equal by value whatever the Go type: `int64(5)`, `"5"` and `json.Number("5")` are the same; `"05"`, `"5.0"` and `json.Number("5e0")` are not `5` (strings are not trimmed or parsed). A nil or empty value never matches (-1, evidence nil); any other type (bool, struct, slice, …) is a mistyped input.

### Context keys

`Can` and `CanTrace` fill the ctx under these keys; bind rule inputs to them with `toulmin.InSpec{Name: ..., Path: []string{key}}` (a second step reads a map key or struct field, e.g. `[]string{"resource", "ExpiresAt"}`).

| Key | Source |
|---|---|
| `from`, `to`, `event` | `TransitionRequest.From`, `.To`, `.Event` |
| `currentState` | `TransitionContext.CurrentState` |
| `user` | `TransitionContext.User` |
| `resource` | `TransitionContext.Resource` |
| `metadata` | `TransitionContext.Metadata` |
| `userID` | `TransitionContext.UserID` |
| `resourceOwnerID` | `TransitionContext.ResourceOwnerID` |

### Spec Types

```go
type OwnerSpec struct{}

type ExpirySpec struct {
    ExpiresAt time.Time
}
```

## Machine

```go
m := state.NewMachine()
m.Add("pending", "accept", "accepted", acceptGraph)
m.Add("pending", "reject", "rejected", rejectGraph)

verdict, err := m.Can(req, ctx)        // verdict only
result, err := m.CanTrace(req, ctx)    // verdict + trace
```

## Mermaid Diagram

```go
fmt.Println(m.Mermaid())
// stateDiagram-v2
//     pending --> accepted : accept
//     pending --> rejected : reject
```

Generated from the same source as runtime guards — always in sync.
