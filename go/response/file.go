//ff:func feature=response type=util control=sequence
//ff:what File — do: 파일을 내려받기(attachment)·바로 보기(inline) 응답으로 (경로 또는 내용)
package response

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// File answers a file (Kind KindFile, Status 0 = OpenAPI success status):
//
//	{key: 맥락["doc"]["key"]} 로 `file`.`Download` 해서 {body: 맥락["data"]} 에 쓴다
//	{content: 맥락["data"], filename: 맥락["doc"]["name"]} 로 `response`.`File` 한다
//
// Inputs (all string, optional): path (a local file the host serves) or
// content (the bytes, e.g. file.Download's body) — exactly one; filename
// (default: base of path), content-type (default: by filename extension,
// else application/octet-stream), disposition ("attachment" default or
// "inline"). See FileData.
func File(ctx toulmin.Context, backing toulmin.Backing) error {
	f, err := readFileData(ctx, backing)
	if err != nil {
		return err
	}
	setKind(ctx, Value{Kind: KindFile, File: f})
	return nil
}
