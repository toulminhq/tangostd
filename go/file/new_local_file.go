//ff:func feature=file type=util control=sequence
//ff:what NewLocalFile — FileModel backed by the local filesystem under root
package file

// NewLocalFile creates a FileModel backed by the local filesystem.
func NewLocalFile(root string) FileModel {
	return &localFile{root: root}
}
