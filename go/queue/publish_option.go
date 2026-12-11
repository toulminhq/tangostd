//ff:type feature=queue type=model
//ff:what PublishOption — PublishTx 옵션 함수 타입
package queue

// PublishOption configures a PublishTx call (see WithDelay, WithPriority).
type PublishOption func(*PublishConfig)
