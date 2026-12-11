//ff:func feature=queue type=util control=sequence
//ff:what WithPriority — 메시지 우선순위를 설정하는 옵션
package queue

// WithPriority sets the message priority ("high", "normal", "low").
func WithPriority(p string) PublishOption {
	return func(c *PublishConfig) { c.Priority = p }
}
