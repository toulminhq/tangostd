//ff:func feature=image type=util control=sequence
//ff:what pngHeader — 시험용: 주어진 크기를 선언하는 PNG 시그니처+IHDR 바이트 (픽셀 없음, 압축 폭탄 헤더)
package image

import (
	"bytes"
	"encoding/binary"
	"hash/crc32"
)

// pngHeader returns a PNG signature and a valid IHDR chunk declaring a
// width × height 8-bit grayscale image, with no pixel data: enough for
// image.DecodeConfig, the shape of a decompression-bomb header.
func pngHeader(width, height uint32) []byte {
	var b bytes.Buffer
	b.WriteString("\x89PNG\r\n\x1a\n")
	ihdr := make([]byte, 17)
	copy(ihdr, "IHDR")
	binary.BigEndian.PutUint32(ihdr[4:], width)
	binary.BigEndian.PutUint32(ihdr[8:], height)
	ihdr[12] = 8 // bit depth; color type 0 (gray), compression, filter, interlace 0
	binary.Write(&b, binary.BigEndian, uint32(13))
	b.Write(ihdr)
	binary.Write(&b, binary.BigEndian, crc32.ChecksumIEEE(ihdr))
	return b.Bytes()
}
