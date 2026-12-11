//ff:func feature=file type=util control=sequence
//ff:what Init — sets the package-level FileModel the Upload/Download/Delete dos use
package file

var defaultModel FileModel

// Init sets the package-level FileModel used by the Upload, Download and
// Delete dos. Call it once at application start.
func Init(model FileModel) {
	defaultModel = model
}
