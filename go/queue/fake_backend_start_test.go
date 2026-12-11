//ff:func feature=queue type=util control=sequence
//ff:what fakeBackend.Start — signals started and blocks until ctx is cancelled
package queue

import "context"

func (f *fakeBackend) Start(ctx context.Context) error {
	close(f.started)
	<-ctx.Done()
	return f.err
}
