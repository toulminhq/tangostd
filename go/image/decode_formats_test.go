//ff:func feature=image type=util control=iteration dimension=1
//ff:what TestDecodeFormats — PNG, JPEG, GIF, BMP, TIFF 입력 디코드
package image

import (
	"bytes"
	"image"
	"image/gif"
	"image/jpeg"
	"image/png"
	"io"
	"testing"

	"golang.org/x/image/bmp"
	"golang.org/x/image/tiff"
)

func TestDecodeFormats(t *testing.T) {
	src := image.NewGray(image.Rect(0, 0, 23, 12))
	encoders := map[string]func(io.Writer, image.Image) error{
		"png": png.Encode, "bmp": bmp.Encode,
		"gif":  func(w io.Writer, i image.Image) error { return gif.Encode(w, i, nil) },
		"jpeg": func(w io.Writer, i image.Image) error { return jpeg.Encode(w, i, nil) },
		"tiff": func(w io.Writer, i image.Image) error { return tiff.Encode(w, i, nil) },
	}
	for name, encode := range encoders {
		var buf bytes.Buffer
		if err := encode(&buf, src); err != nil {
			t.Fatal(name, err)
		}
		img, err := decodeBounded(buf.Bytes())
		if err != nil || img.Bounds() != src.Bounds() {
			t.Fatalf("%s: %v", name, err)
		}
	}
}
