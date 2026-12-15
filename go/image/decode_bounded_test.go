//ff:func feature=image type=util control=iteration dimension=1
//ff:what TestDecodeBounded — 상한을 넘는 크기를 선언한 이미지는 디코드 전에 payload_too_large, 상한 안 이미지는 그대로 디코드한다
package image

import (
	"bytes"
	"errors"
	stdimage "image"
	"image/png"
	"testing"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestDecodeBounded(t *testing.T) {
	bomb := pngHeader(100000, 100000)
	for _, fn := range []func(toulmin.Context, toulmin.Backing) error{Thumbnail, OgImage} {
		err := fn(toulmin.NewContext(), toulmin.Backing{toulmin.InSpec{Name: "data", Value: bomb}, toulmin.OutSpec{Name: "data", Path: []string{"out"}}})
		var se *toulminerrors.ServiceError
		if !errors.As(err, &se) || se.Status != 0 || se.Code != "payload_too_large" {
			t.Fatalf("bomb: %v", err)
		}
	}
	if _, err := decodeBounded(pngHeader(maxPixels/1000+1, 1000)); err == nil {
		t.Fatal("one row over the limit: want error")
	}
	var buf bytes.Buffer
	if err := png.Encode(&buf, stdimage.NewGray(stdimage.Rect(0, 0, 300, 200))); err != nil {
		t.Fatal(err)
	}
	img, err := decodeBounded(buf.Bytes())
	if err != nil || img.Bounds().Dx() != 300 {
		t.Fatalf("normal image: %v, %v", img, err)
	}
	if _, err := decodeBounded([]byte("not an image")); err == nil {
		t.Fatal("garbage: want error")
	}
}
