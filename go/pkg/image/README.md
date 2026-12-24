# image

이미지 바이트를 받아 OG 이미지·썸네일 PNG로 바꾸는 패키지 (ssac `pkg/image`에서 옮김).

## 개요

입력은 원본 이미지 바이트(`[]byte`), 출력은 고정 규격으로 크롭·리사이즈한 PNG 바이트(`[]byte`)다. 상태도 외부 저장소 의존도 없다(저장은 `tangstd/file`·`tangstd/storage` 몫).

두 함수 모두 tangine do 꼴(`func(ctx tangine.Context, backing tangine.Backing) error`)이다. 입력은 이름 붙은 in으로 받고, 출력은 호출 자리가 선언한 out으로 쓴다(`backing.Set`). TANGDOWN 문서에서 부를 수 있는 함수 목록은 `Funcs`(tangine.Registry)다.

| 함수 | 꼴 | in | out |
|---|---|---|---|
| `Thumbnail` | do | `data: "[]byte"` | `data: "[]byte"` (200x200 PNG) |
| `OgImage` | do | `data: "[]byte"` | `data: "[]byte"` (1200x630 PNG) |

Go 표준 라이브러리와 [`golang.org/x/image`](https://pkg.go.dev/golang.org/x/image)를 사용한다.

1. `image.DecodeConfig`로 헤더의 크기를 먼저 읽어 4천만 픽셀(`maxPixels`)을 넘으면 디코드하지 않고 payload_too_large `*errors.ServiceError`를 돌려준다(압축 폭탄 방어). 그다음 `image.Decode` — PNG, JPEG, GIF, BMP, TIFF를 자동 감지한다. 애니메이션은 첫 프레임을 읽는다.
2. `draw.Kernel`에 Lanczos3 필터를 적용해 비율을 유지하며 중앙을 잘라 크기를 맞춘다.
3. `png.Encode` — 항상 PNG로 출력

## 공개 API

### Thumbnail (do)

이미지를 **200x200** 정사각형 썸네일로 크롭·리사이즈해 PNG로 쓴다.

- in `data` — 원본 이미지 바이트
- out `data` — PNG 바이트

### OgImage (do)

이미지를 **1200x630** OG 규격으로 크롭·리사이즈해 PNG로 쓴다.

- in `data` — 원본 이미지 바이트
- out `data` — PNG 바이트

에러(두 함수 같음): `data` 입력이 없거나 `[]byte`가 아님, `image.Decode` 실패(지원하지 않는 포맷·깨진 이미지), `png.Encode` 실패.

## 사용 예시

```go
raw, _ := os.ReadFile("photo.jpg")
ctx := tangine.NewContext()

err := image.OgImage(ctx, tangine.Backing{
    tangine.InSpec{Name: "data", Value: raw},
    tangine.OutSpec{Name: "data", Path: []string{"og"}},
})
if err != nil { log.Fatal(err) }

err = image.Thumbnail(ctx, tangine.Backing{
    tangine.InSpec{Name: "data", Value: raw},
    tangine.OutSpec{Name: "data", Path: []string{"thumb"}},
})
if err != nil { log.Fatal(err) }

og, _ := ctx.Get("og")
_ = os.WriteFile("og.png", og.([]byte), 0o644)
```
