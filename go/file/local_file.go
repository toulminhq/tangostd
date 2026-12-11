//ff:type feature=file type=model
//ff:what localFile — FileModel backed by the local filesystem under a root directory
package file

type localFile struct {
	root string
}
