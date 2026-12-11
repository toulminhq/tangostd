//ff:func feature=authz type=util control=sequence
//ff:what Ownerships — Init 에 등록된 @ownership 매핑 목록을 돌려준다
package authz

// Ownerships returns the registered @ownership mappings so validators and
// codegen can enumerate required owner-lookup queries without reaching into
// package-private state.
func Ownerships() []OwnershipMapping { return globalOwnerships }
