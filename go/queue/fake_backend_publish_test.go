//ff:func feature=queue type=util control=sequence
//ff:what fakeBackend.Publish — records topic, data, cfg and returns the preset error
package queue

import "context"

func (f *fakeBackend) Publish(_ context.Context, topic string, data []byte, cfg PublishConfig) error {
	f.topic, f.data, f.cfg = topic, string(data), cfg
	return f.err
}
