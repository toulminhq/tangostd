//ff:func feature=image type=util control=sequence
//ff:what decodeBounded — 헤더로 크기를 먼저 읽고 픽셀 수가 상한을 넘으면 payload_too_large, 아니면 이미지를 디코드한다
package image

import (
	"bytes"
	"fmt"
	stdimage "image"
	_ "image/gif"
	_ "image/jpeg"

	tangineerrors "github.com/tangine/tangstd/go/pkg/errors"
	_ "golang.org/x/image/bmp"
	_ "golang.org/x/image/tiff"
)

// maxPixels is the largest image (width × height) Thumbnail and OgImage
// decode: 40 megapixels, about 160 MB as NRGBA. A few kilobytes of PNG or
// GIF can declare a 100000 × 100000 canvas, and decoding it would allocate
// tens of gigabytes (a decompression bomb).
const maxPixels = 40_000_000

// decodeBounded reads the image header first (image.DecodeConfig) and
// refuses an image over maxPixels with a payload_too_large ServiceError before any pixel
// is decoded; otherwise it decodes data with image.Decode.
func decodeBounded(data []byte) (stdimage.Image, error) {
	cfg, _, err := stdimage.DecodeConfig(bytes.NewReader(data))
	if err != nil {
		return nil, err
	}
	if px := int64(cfg.Width) * int64(cfg.Height); px > maxPixels {
		return nil, &tangineerrors.ServiceError{Code: "payload_too_large", Message: "image too large", Cause: fmt.Errorf("image: %dx%d is %d pixels, over %d", cfg.Width, cfg.Height, px, maxPixels)}
	}
	img, _, err := stdimage.Decode(bytes.NewReader(data))
	return img, err
}
