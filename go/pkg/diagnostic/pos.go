//ff:type feature=diagnostic type=model
//ff:what Pos — SSOT 원문 안의 위치(파일, 1부터 세는 줄·바이트 열, 0은 모름)
package diagnostic

// Pos is a location in an SSOT source file. Line and Col are 1-based; 0
// means unknown (a whole-file problem has Line 0, a line-only one Col 0).
//
// Col counts bytes from the start of the line, as go/token does, in every
// SSOT. Parsers that report another unit convert before building a Pos:
// yaml.v3 counts characters (see ByteCol), pg_query counts characters
// from the start of the file.
type Pos struct {
	File string
	Line int
	Col  int
}
