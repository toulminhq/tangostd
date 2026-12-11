//ff:func feature=queue type=util control=selection
//ff:what Init — 큐를 memory 백엔드로 초기화한다 (durable 백엔드는 SetBackend)
package queue

import (
	"context"
	"errors"
	"sync"
)

var (
	// ErrNotInitialized — Publish/PublishTx called before Init or SetBackend.
	ErrNotInitialized = errors.New("queue: not initialized, call Init first")
	// ErrUnknownBackend — unsupported backend name passed to Init.
	ErrUnknownBackend = errors.New("queue: unknown backend")
)

// singleton state. Exported via the package-level Publish/Subscribe helpers so
// runtime code need not pass a queue handle through every call site.
var (
	mu       sync.RWMutex
	handlers map[string][]func(ctx context.Context, msg []byte) error
	backend  Backend
	cancel   context.CancelFunc
	done     chan struct{}
	inited   bool
)

// Init initializes the queue with the memory backend. For durable backends
// (postgres, redis, etc.) callers use SetBackend(b) after constructing the
// Backend implementation against the user's sqlc Queries.
//
// Only "memory" is accepted. Any other name (including "postgres") returns
// an error; the caller must instead call SetBackend(externalImpl) directly.
func Init(ctx context.Context, backendName string) error {
	mu.Lock()
	defer mu.Unlock()

	switch backendName {
	case "memory":
		backend = newMemoryBackend()
	default:
		return errors.New("queue: Init only accepts \"memory\"; use SetBackend for durable backends")
	}

	handlers = make(map[string][]func(ctx context.Context, msg []byte) error)
	inited = true
	_ = ctx // reserved for backends that need ctx at init
	return nil
}
