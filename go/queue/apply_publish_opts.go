//ff:func feature=queue type=util control=iteration dimension=1
//ff:what applyPublishOpts — 발행 옵션을 적용한 설정을 돌려준다 (기본 priority normal)
package queue

func applyPublishOpts(opts []PublishOption) PublishConfig {
	cfg := PublishConfig{Priority: "normal"}
	for _, o := range opts {
		o(&cfg)
	}
	return cfg
}
