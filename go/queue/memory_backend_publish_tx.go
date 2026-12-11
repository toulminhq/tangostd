//ff:func feature=queue type=util control=sequence
//ff:what memoryBackend.PublishTx — memory 는 tx 발행을 지원하지 않아 ErrTxUnsupported
package queue

import "context"

// PublishTx always returns ErrTxUnsupported: synchronous dispatch cannot
// honour transaction semantics.
func (m *memoryBackend) PublishTx(_ context.Context, _ any, _ string, _ []byte, _ PublishConfig) error {
	return ErrTxUnsupported
}
