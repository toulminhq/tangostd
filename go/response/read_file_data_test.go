//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestReadFileData — 경로·내용 기본값, 지정 값, 둘 다/둘 다 없음, .. 경로, 타입·disposition 오류
package response

import (
	"reflect"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestReadFileData(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("data", "PDF")
	in := func(n string, v any) toulmin.InSpec { return toulmin.InSpec{Name: n, Value: v} }
	good := map[string]struct {
		backing toulmin.Backing
		want    FileData
	}{
		"path": {toulmin.Backing{in("path", "/srv/docs/r.pdf")},
			FileData{Path: "/srv/docs/r.pdf", Filename: "r.pdf", ContentType: "application/pdf", Disposition: "attachment"}},
		"content": {toulmin.Backing{toulmin.InSpec{Name: "content", Path: []string{"data"}}, in("filename", "x.unknownext"), in("disposition", "inline")},
			FileData{Content: []byte("PDF"), Filename: "x.unknownext", ContentType: "application/octet-stream", Disposition: "inline"}},
		"set": {toulmin.Backing{in("path", "/a/b"), in("filename", "c.bin"), in("content-type", "text/csv")},
			FileData{Path: "/a/b", Filename: "c.bin", ContentType: "text/csv", Disposition: "attachment"}},
	}
	for name, c := range good {
		got, err := readFileData(ctx, c.backing)
		if err != nil || !reflect.DeepEqual(got, c.want) {
			t.Errorf("%s: got %#v %v", name, got, err)
		}
	}
	bad := []toulmin.Backing{
		nil,
		{in("path", "/a"), in("content", "x")},
		{in("path", 1)},
		{in("path", "/srv/../etc/passwd")},
		{in("path", "/a"), in("disposition", "download")},
	}
	for i, s := range bad {
		if _, err := readFileData(ctx, s); err == nil {
			t.Errorf("bad %d: want error", i)
		}
	}
}
