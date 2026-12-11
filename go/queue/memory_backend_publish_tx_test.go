//ff:func feature=queue type=util control=sequence
//ff:what TestMemoryBackendPublishTx — 항상 ErrTxUnsupported
package queue

import (
	"context"
	"errors"
	"testing"
)

func TestMemoryBackendPublishTx(t *testing.T) {
	m := &memoryBackend{}
	if err := m.PublishTx(context.Background(), nil, "t", nil, PublishConfig{}); !errors.Is(err, ErrTxUnsupported) {
		t.Fatalf("got %v", err)
	}
}
