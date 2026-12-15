//ff:type feature=file type=model
//ff:what recordsModel — track source ownership in stream tests
package file

import "io"

type recordsModel struct {
	FileModel
	io.Reader
	opened, closed int
	closeErr       error
}
