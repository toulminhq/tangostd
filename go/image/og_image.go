//ff:func feature=image type=util control=sequence
//ff:what OgImage — do: 이미지를 OG 규격(1200x630)으로 크롭해 PNG 바이트를 data로 쓴다
package image

import (
	"bytes"

	"github.com/disintegration/imaging"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func ogImage
// @description 이미지를 OG 이미지 규격(1200x630)으로 크롭하여 PNG로 출력한다
//
// OgImage reads data (image bytes: JPEG, PNG, GIF, ...) and writes data as a
// 1200x630 PNG (center crop, Lanczos). It fails when the image cannot be
// decoded or encoded, or (payload_too_large) when it is over maxPixels.
func OgImage(ctx toulmin.Context, backing toulmin.Backing) error {
	data, err := toulmin.Arg[[]byte](ctx, backing, "data")
	if err != nil {
		return err
	}
	src, err := decodeBounded(data)
	if err != nil {
		return err
	}
	og := imaging.Fill(src, 1200, 630, imaging.Center, imaging.Lanczos)
	var buf bytes.Buffer
	// PNG-encoding a decoded image into a bytes.Buffer cannot fail.
	_ = imaging.Encode(&buf, og, imaging.PNG)
	return backing.Set(ctx, "data", buf.Bytes())
}
