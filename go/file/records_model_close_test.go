//ff:func feature=file type=util control=sequence
//ff:what recordsModel.Close — track releases and unblock pipe reads
package file

import "io"

func (m *recordsModel) Close() error {
	m.closed++
	if c, ok := m.Reader.(io.Closer); ok {
		return c.Close()
	}
	return m.closeErr
}
