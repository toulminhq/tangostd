//ff:func feature=image type=util control=iteration dimension=1
//ff:what TestFillPNG — 중앙 반투명 영역의 유지와 출력 오류 전달
package image

import (
	"bytes"
	"errors"
	"image"
	"image/color"
	"image/draw"
	"image/png"
	"io"
	"testing"
)

func TestFillPNG(t *testing.T) {
	for _, size := range []image.Point{{900, 300}, {300, 900}, {30, 10}, {10, 30}} {
		src := image.NewRGBA(image.Rectangle{Min: image.Pt(2, 4), Max: size.Add(image.Pt(2, 4))})
		b := src.Bounds()
		if size.X > size.Y {
			b.Min.X += size.X / 3
			b.Max.X -= size.X / 3
		} else {
			b.Min.Y += size.Y / 3
			b.Max.Y -= size.Y / 3
		}
		draw.Draw(src, b, image.NewUniform(color.RGBA{0, 128, 0, 128}), image.Point{}, draw.Src)
		var buf bytes.Buffer
		if err := fillPNG(&buf, src, 200, 200); err != nil {
			t.Fatal(err)
		}
		dst, err := png.Decode(&buf)
		if err != nil {
			t.Fatal(err)
		}
		r, g, blue, a := dst.At(100, 100).RGBA()
		if r != 0 || blue != 0 || g < 32000 || a < 32000 || a > 34000 {
			t.Fatalf("size=%v center %d %d %d %d", size, r, g, blue, a)
		}
	}
	reader, writer := io.Pipe()
	reader.Close()
	if err := fillPNG(writer, image.NewGray(image.Rect(0, 0, 1, 1)), 1, 1); !errors.Is(err, io.ErrClosedPipe) {
		t.Fatalf("write error: %v", err)
	}
}
