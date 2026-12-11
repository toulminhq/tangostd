//ff:type feature=response type=model
//ff:what FileData — the file a KindFile response sends: a local path or bytes, name, type, disposition
package response

// FileData is the file of a KindFile response. Exactly one of Path (a local
// file the host serves) and Content (the bytes, e.g. file.Download's body) is
// set. Filename is the download name (default: the base name of Path),
// ContentType the media type (default: by Filename's extension, else
// application/octet-stream), Disposition "attachment" (default) or "inline".
// The host writes Content-Disposition as
// mime.FormatMediaType(Disposition, map[string]string{"filename": Filename}).
type FileData struct {
	Path        string
	Content     []byte
	Filename    string
	ContentType string
	Disposition string
}
