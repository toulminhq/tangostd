//ff:type feature=policy type=model
//ff:what nilUserClaims — 시험용 사용자 claims 구조체 (타입 있는 nil 사용자 판정)
package policy

// nilUserClaims is a claims struct whose nil pointer stands for "no user".
type nilUserClaims struct{ ID string }
