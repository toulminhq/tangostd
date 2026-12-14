# authz

Register a trusted application rule with `Init(policy, ownerships)` before serving requests.
The rule receives the original Toulmin context and backing and can evaluate a TANGO case.
`Check` requires string `action` and `resource`. Optional inputs are `resource-id` (string),
`claim` (any) and `owners` (map of resource to ID to owner). The host loads ownership data.

Only +1 without error rebuts the default denial. A missing rule, invalid inputs or
a partial verdict deny access. `Init(nil, ...)` clears any previous rule.
The existing `DISABLE_AUTHZ=1` override skips authorization.
