//ff:func feature=queue type=util control=sequence
//ff:what SetBackend — 외부에서 만든 Backend 를 설치한다 (이미 등록된 핸들러는 유지)
package queue

import "context"

// SetBackend installs an externally constructed Backend (e.g. a generated
// postgres implementation). Use this from main.go after building the backend
// from the user's sqlc Queries:
//
//	q := db.New(pool)
//	queue.SetBackend(postgresqueue.NewPostgres(q))
//
// Handlers registered via Subscribe before SetBackend survive the swap.
func SetBackend(b Backend) {
	mu.Lock()
	defer mu.Unlock()
	backend = b
	if handlers == nil {
		handlers = make(map[string][]func(ctx context.Context, msg []byte) error)
	}
	inited = true
}
