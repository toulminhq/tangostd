//ff:func feature=image type=util control=sequence
//ff:what TestThumbnail — writes a 200x200 PNG; missing data and undecodable bytes are errors
package image

import (
	"bytes"
	stdimage "image"
	"image/png"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestThumbnail(t *testing.T) {
	var src bytes.Buffer
	if err := png.Encode(&src, stdimage.NewRGBA(stdimage.Rect(0, 0, 40, 30))); err != nil {
		t.Fatal(err)
	}
	ctx := toulmin.NewContext()
	err := Thumbnail(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "data", Value: src.Bytes()},
		toulmin.OutSpec{Name: "data", Path: []string{"thumb"}},
	})
	if err != nil {
		t.Fatal(err)
	}
	out, _ := ctx.Get("thumb")
	cfg, err := png.DecodeConfig(bytes.NewReader(out.([]byte)))
	if err != nil || cfg.Width != 200 || cfg.Height != 200 {
		t.Fatalf("thumb: %v %v", err, cfg)
	}
	if err := Thumbnail(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("missing data: want error")
	}
	if err := Thumbnail(ctx, toulmin.Backing{toulmin.InSpec{Name: "data", Value: []byte("not an image")}}); err == nil {
		t.Fatal("bad image: want error")
	}
}
