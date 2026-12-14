//ff:func feature=image type=util control=sequence
//ff:what TestOgImage — writes a 1200x630 PNG; missing data and undecodable bytes are errors
package image

import (
	"bytes"
	stdimage "image"
	"image/png"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestOgImage(t *testing.T) {
	var src bytes.Buffer
	if err := png.Encode(&src, stdimage.NewRGBA(stdimage.Rect(0, 0, 40, 30))); err != nil {
		t.Fatal(err)
	}
	ctx := toulmin.NewContext()
	err := OgImage(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "data", Value: src.Bytes()},
		toulmin.OutSpec{Name: "data", Path: []string{"og"}},
	})
	if err != nil {
		t.Fatal(err)
	}
	out, _ := ctx.Get("og")
	cfg, err := png.DecodeConfig(bytes.NewReader(out.([]byte)))
	if err != nil || cfg.Width != 1200 || cfg.Height != 630 {
		t.Fatalf("og: %v %v", err, cfg)
	}
	if err := OgImage(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("missing data: want error")
	}
	if err := OgImage(ctx, toulmin.Backing{toulmin.InSpec{Name: "data", Value: []byte("not an image")}}); err == nil {
		t.Fatal("bad image: want error")
	}
}
