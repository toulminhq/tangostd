//ff:type feature=queue type=model
//ff:what PublishConfig — 발행 한 번의 옵션 구조체 (외부 Backend 구현체도 참조)
package queue

// PublishConfig holds options applied to a single Publish / PublishTx call.
// Exported because Backend implementations provided outside the queue package
// must be able to name the config type in their method signatures, and read
// Priority / Delay when translating into their own driver calls (priority
// ordering, deliver_at offset).
type PublishConfig struct {
	Delay    int    // seconds
	Priority string // "high", "normal", "low"
}
