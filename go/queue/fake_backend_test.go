//ff:type feature=queue type=model
//ff:what fakeBackend — test Backend + Starter that records calls
package queue

// fakeBackend records the last publish and can fail on demand. Its Start
// closes started (when set) and blocks until ctx is cancelled.
type fakeBackend struct {
	topic   string
	data    string
	tx      any
	cfg     PublishConfig
	err     error
	started chan struct{}
}
