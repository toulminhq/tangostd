//ff:func feature=file type=util control=sequence
//ff:what recordsModel.Download — open the test source
package file

import (
	"context"
	"io"
)

func (m *recordsModel) Download(context.Context, string) (io.ReadCloser, error) {
	m.opened++
	return m, nil
}
