# price

**Stop nesting if-else for discount logic. Declare rules, exceptions, and caps.**

Price judgment framework built on toulmin defeats graph. Discount conditions are warrants, stacking conflicts are defeat edges, audit trail is built-in. Qualifier stays at 1.0 — discount info lives in spec where it belongs.

User is `any` — the framework does not impose a concrete User type. Membership is read from the `membership` input, which `Pricer.Evaluate` fills from `PriceContext.Membership`.

## Install

```go
import "github.com/toulminhq/tangostd/go/price"
```

## Quick Start

Rules read their inputs from `toulmin.InSpec`s (name → ctx path or literal). `Pricer.Evaluate` puts the request and price context into ctx under fixed keys (`basePrice`, `quantity`, `coupons`, `promotions`, `membership`, `requestMetadata`, ...), so the graph points each rule input at its key:

```go
in := func(name, key string) toulmin.InSpec {
    return toulmin.InSpec{Name: name, Path: []string{key}}
}

g := toulmin.NewGraph("product:discount")
coupon := g.Rule(price.HasCoupon).
    With(in("base-price", "basePrice")).
    With(in("coupons", "coupons")).
    With(&price.DiscountSpec{Name: "SAVE30", Rate: 0.3, Max: 50000})
basic := g.Rule(price.IsMemberLevel).
    With(in("membership", "membership")).
    With(&price.MemberSpec{
        Level:    "basic",
        Discount: &price.DiscountSpec{Name: "basic", Rate: 0.1},
    })
noStack := g.Counter(price.IsAlreadyDiscounted).With(in("request-metadata", "requestMetadata"))
noStack.Attacks(coupon)
noStack.Attacks(basic)

pricer := price.NewPricer(g, nil)
result, _ := pricer.Evaluate(req, ctx)
// result.FinalPrice, result.TotalDiscount, result.AppliedDiscounts
```

## DiscountSpec

```go
type DiscountSpec struct {
    Name  string  // "SAVE30", "basic", "blackfriday"
    Rate  float64 // percentage (0.3 = 30%). 0 = not applied
    Fixed float64 // fixed amount (5000). 0 = not applied
    Min   float64 // minimum discount guarantee. 0 = no minimum
    Max   float64 // maximum discount cap. 0 = no cap
}
```

Discount = BasePrice * Rate + Fixed, then clamped by Min/Max.

## MemberSpec

```go
type MemberSpec struct {
    Level    string        // "basic", "gold", "vip"
    Discount *DiscountSpec // discount to apply if matched
}
```

## BulkOrderSpec

```go
type BulkOrderSpec struct {
    MinQuantity int // minimum quantity for bulk order
}
```

## Rules

Every rule returns +1 when it holds and -1 otherwise; a missing or mistyped input is -1 with the input error as evidence. Discount rules put the matched `*DiscountSpec` in the evidence for `Pricer`.

| Rule | In | Criterion spec | Description |
|---|---|---|---|
| `HasCoupon` | `base-price: float64`, `coupons: []Coupon`, `discount: *DiscountSpec` | `*DiscountSpec` | Some coupon's MinPrice <= base price |
| `IsMemberLevel` | `membership: string`, `level: string`, `discount: *DiscountSpec` (optional) | `*MemberSpec` (Level, Discount) | Membership matches the level |
| `HasActivePromotion` | `promotions: []Promotion`, `discount: *DiscountSpec` | `*DiscountSpec` (Name) | Promotion named like the discount is active |
| `IsAlreadyDiscounted` | `request-metadata: map[string]any` | - | Request metadata has discounted=true (Rebuttal) |
| `IsBulkOrder` | `quantity: int64`, `min-quantity: int64` | `*BulkOrderSpec` (MinQuantity) | Order quantity >= minimum |

The criterion (`discount`, `level`, `min-quantity`) comes from the typed spec when one is attached with `.With(spec)` (or a TANGO criterion clause), else from the named input. Numeric inputs accept float64, int64 (TANGO literals) or int.

All rules above are registered in `Funcs` (a `toulmin.Registry`, keyed by function name) for TANGO documents, with the `in:` names above as Usage.

## Pricer

```go
pricer := price.NewPricer(g, totalCap)  // totalCap optional
result, err := pricer.Evaluate(req, ctx)
```

1. Collects discounts only when the final verdict is positive. A defeated discount stays in the trace and contributes nothing to the total.
2. Computes each: BasePrice * Rate + Fixed, clamped by Min/Max
3. Sums all discounts, applies totalCap if set
4. Returns FinalPrice, TotalDiscount, AppliedDiscounts, Trace
