# approve

**Stop nesting if-else for approval logic. Declare steps, rules, and exceptions.**

Multi-step approval workflow built on toulmin defeats graph. Each step is a graph, exceptions are defeat edges, audit trail is built-in.

Approver is `any` — the framework does not impose a concrete Approver type. Field access is done via `ApprovalContext` fields that `Flow.Evaluate` sets in `ctx`; rules read them through `InSpec` paths.

## Install

```go
import "github.com/toulminhq/tangostd/go/approve"
```

## Quick Start

Rules read their inputs from `toulmin.InSpec`s (name → ctx path or literal). `Flow.Evaluate` puts the request and approval context into ctx under fixed keys (`amount`, `budget`, `approverRole`, `requestMetadata`, ...), so the graph points each rule input at its key:

```go
in := func(name, key string) toulmin.InSpec {
    return toulmin.InSpec{Name: name, Path: []string{key}}
}

g := toulmin.NewGraph("expense:budget")
budget := g.Rule(approve.IsUnderBudget).With(in("amount", "amount")).With(in("budget", "budget"))
manager := toulmin.NewGraph("expense:manager")
manager.Rule(approve.HasApprovalRole).
    With(in("approver-role", "approverRole")).
    With(&approve.ApproverSpec{Role: "manager"})
frozen := g.Counter(approve.IsBudgetFrozen).With(in("budget", "budget"))
urgent := g.Except(approve.IsUrgent).With(in("request-metadata", "requestMetadata"))
frozen.Attacks(budget)
urgent.Attacks(frozen)

f := approve.NewFlow("expense").
    AddStep("manager", manager).
    AddStep("budget", g)

result, _ := f.Evaluate(req, func(step string) *approve.ApprovalContext {
    return &approve.ApprovalContext{
        Approver:     myApprover, // your domain Approver type
        ApproverRole: "manager",
        Budget:       deptBudget,
        OrgTree:      orgTree,
    }
})
```

## Rules

Every rule returns +1 when it holds and -1 otherwise; a missing or mistyped input is -1 with the input error as evidence.

| Rule | In | Criterion spec | Description |
|---|---|---|---|
| `IsDirectManager` | `org-tree: OrgTree`, `approver-id: string`, `requester-id: string` | - | Approver is requester's direct manager |
| `IsUnderBudget` | `amount: float64`, `budget: *Budget` | - | Amount <= budget.Remaining |
| `IsBudgetFrozen` | `budget: *Budget` | - | Budget is frozen (Rebuttal) |
| `HasApprovalRole` | `approver-role: string`, `role: string` | `*ApproverSpec` (Role) | Approver role is non-empty and matches the wanted role |
| `IsAboveLevel` | `approver-level: int64`, `level: int64` | `*ApproverSpec` (Level) | Approver level >= minimum level |
| `IsSmallAmount` | `amount: float64`, `max: float64` | `*ThresholdSpec` (Max) | Amount <= threshold |
| `IsUrgent` | `request-metadata: map[string]any` | - | Request metadata has urgent=true |
| `IsCEOOverride` | `approver-role: string` | - | Approver role is "ceo" |

The criterion (`role`, `level`, `max`) comes from the typed spec when one is attached with `.With(spec)` (or a TANGO criterion clause), else from the named input. Numeric inputs accept float64, int64 (TANGO literals) or int.

`Funcs` (`toulmin.Registry`) lists every rule above by Go function name for TANGO documents, with the `in:` names above as Usage.

### Spec Types

```go
type ApproverSpec struct {
    Role  string // role to match (for HasApprovalRole)
    Level int    // minimum level (for IsAboveLevel)
}

type ThresholdSpec struct {
    Max float64 // amount threshold
}
```

## Flow

```go
f := approve.NewFlow("expense").
    AddStep("manager", mgrGraph).
    AddStep("finance", finGraph)
```

- Steps run sequentially. Each must pass (verdict > 0).
- Use a separate step for each required condition. In the Quick Start example, the manager role and the budget check are both mandatory.
- The engine omits inactive warrants (rule verdict −1). An empty result rejects the step. When a step has multiple active warrants, the lowest final verdict determines its result. The trace includes all returned warrants in registration order.
- Stops at first rejection
- Each step gets its own `ApprovalContext` via `StepContextFunc`
