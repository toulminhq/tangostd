//ff:func feature=response type=util control=selection
//ff:what readFileData — reads File's inputs into a FileData with defaults (name, type, disposition)
package response

import (
	"fmt"
	"path/filepath"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// readFileData reads path or content (exactly one), filename (default: base
// of path), content-type (default: contentTypeOf(filename)) and disposition
// ("attachment" default, or "inline"). A path with a ".." element is an
// error, so a path built from request data cannot climb out of its directory.
func readFileData(ctx toulmin.Context, backing toulmin.Backing) (FileData, error) {
	s, err := optStrings(ctx, backing, "path", "content", "filename", "content-type", "disposition")
	if err != nil {
		return FileData{}, err
	}
	_, hasContent := backing.Get(ctx, "content")
	f := FileData{Path: s["path"], Filename: s["filename"], ContentType: s["content-type"], Disposition: s["disposition"]}
	switch {
	case (f.Path == "") == !hasContent:
		return FileData{}, fmt.Errorf("response: File: give exactly one of path and content")
	case hasDotDot(f.Path):
		return FileData{}, fmt.Errorf("response: File: path %q has a \"..\" element", f.Path)
	case hasContent:
		f.Content = []byte(s["content"])
	case f.Filename == "":
		f.Filename = filepath.Base(f.Path)
	}
	if f.ContentType == "" {
		f.ContentType = contentTypeOf(f.Filename)
	}
	if f.Disposition == "" {
		f.Disposition = "attachment"
	}
	if f.Disposition != "attachment" && f.Disposition != "inline" {
		return FileData{}, fmt.Errorf("response: File: disposition %q is not attachment or inline", f.Disposition)
	}
	return f, nil
}
