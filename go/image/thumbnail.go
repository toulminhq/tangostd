//ff:func feature=image type=util control=sequence
//ff:what Thumbnail — do: 이미지를 200x200 정사각형으로 크롭해 PNG 바이트를 data로 쓴다
package image

import (
	"bytes"

	"github.com/disintegration/imaging"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func thumbnail
// @description 이미지를 200x200 정사각형으로 크롭하여 PNG 썸네일을 생성한다
//
// Thumbnail reads data (image bytes: JPEG, PNG, GIF, ...) and writes data
// as a 200x200 PNG (center crop, Lanczos). It fails when the image cannot be
// decoded or encoded, or (payload_too_large) when it is over maxPixels.
func Thumbnail(ctx toulmin.Context, backing toulmin.Backing) error {
	data, err := toulmin.Arg[[]byte](ctx, backing, "data")
	if err != nil {
		return err
	}
	src, err := decodeBounded(data)
	if err != nil {
		return err
	}
	thumb := imaging.Fill(src, 200, 200, imaging.Center, imaging.Lanczos)
	var buf bytes.Buffer
	// PNG-encoding a decoded image into a bytes.Buffer cannot fail.
	_ = imaging.Encode(&buf, thumb, imaging.PNG)
	return backing.Set(ctx, "data", buf.Bytes())
}
