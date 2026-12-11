//ff:type feature=queue type=model
//ff:what txKey — Go context 값 키: WithTx 가 실은 호출자 트랜잭션 (패키지 밖에서 충돌 불가)
package queue

// txKey is the unexported context.Context value key under which WithTx
// stores the caller's transaction. Being an unexported type, no other
// package can read or overwrite the value by accident.
type txKey struct{}
