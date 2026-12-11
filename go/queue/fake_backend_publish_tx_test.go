//ff:func feature=queue type=util control=sequence
//ff:what fakeBackend.PublishTx — records tx, topic, data, cfg and returns the preset error
package queue

import "context"

func (f *fakeBackend) PublishTx(_ context.Context, tx any, topic string, data []byte, cfg PublishConfig) error {
	f.tx, f.topic, f.data, f.cfg = tx, topic, string(data), cfg
	return f.err
}
