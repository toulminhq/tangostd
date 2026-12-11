//ff:type feature=file type=interface
//ff:what FileModel — file/object storage contract (Upload/Download/Delete by key)
package file

import (
	"context"
	"io"
)

// FileModel provides file/object storage operations.
type FileModel interface {
	Upload(ctx context.Context, key string, body io.Reader) error
	Download(ctx context.Context, key string) (io.ReadCloser, error)
	Delete(ctx context.Context, key string) error
}
