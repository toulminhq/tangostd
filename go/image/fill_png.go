//ff:func feature=image type=util control=sequence
//ff:what fillPNG — 중앙 크롭과 Lanczos3 리샘플링 후 PNG를 쓴다
package image

import (
	"image"
	"image/png"
	"io"
	"math"

	"golang.org/x/image/draw"
)

var lanczos3 = draw.Kernel{Support: 3, At: func(t float64) float64 {
	if t == 0 {
		return 1
	}
	x := math.Pi * t
	return math.Sin(x) / x * (math.Sin(x/3) / (x / 3))
}}

func fillPNG(w io.Writer, src image.Image, width, height int) error {
	dst := image.NewRGBA(image.Rect(0, 0, width, height))
	sr, dr := centerRects(src.Bounds(), dst.Bounds())
	lanczos3.Scale(dst, dr, src, sr, draw.Src, nil)
	return png.Encode(w, dst)
}
