//ff:func feature=queue type=util control=sequence
//ff:what WithDelay — 메시지 전달 지연 시간(초)을 설정하는 옵션
package queue

// WithDelay sets the delivery delay in seconds.
func WithDelay(seconds int) PublishOption {
	return func(c *PublishConfig) { c.Delay = seconds }
}
