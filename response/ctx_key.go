//ff:type feature=response type=model
//ff:what CtxKey — the reserved ctx key "response" that holds the Value
package response

// CtxKey is the reserved ctx key under which the do functions keep the Value.
// Hosts read it with From; TANGO documents should not write ctx["response"]
// themselves.
const CtxKey = "response"
