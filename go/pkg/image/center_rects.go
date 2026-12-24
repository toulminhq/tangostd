//ff:func feature=image type=util control=selection
//ff:what centerRects — 출력 비율에 맞춘 중앙 영역과 크기 변환 범위를 정한다
package image

import (
	"image"
	"math"
)

func centerRects(src, dst image.Rectangle) (image.Rectangle, image.Rectangle) {
	sw, sh := float64(src.Dx()), float64(src.Dy())
	dw, dh := float64(dst.Dx()), float64(dst.Dy())
	scale := max(dw/sw, dh/sh)
	// For small inputs avoid rounding away a fractional source pixel. Let
	// Scale clip to dst, bounding its work buffers for extreme aspect ratios.
	if min(sw, sh) < 100 && max(sw, sh)*scale <= 4096 {
		w, h := int(math.Round(sw*scale)), int(math.Round(sh*scale))
		origin := dst.Min.Sub(image.Pt((w-dst.Dx())/2, (h-dst.Dy())/2))
		return src, image.Rect(0, 0, w, h).Add(origin)
	}
	w, h := max(1, int(math.Round(dw/scale))), max(1, int(math.Round(dh/scale)))
	origin := src.Min.Add(image.Pt((src.Dx()-w)/2, (src.Dy()-h)/2))
	return image.Rect(0, 0, w, h).Add(origin), dst
}
