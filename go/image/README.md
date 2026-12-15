# image

이미지 바이트를 받아 OG 이미지·썸네일 PNG로 바꾸는 패키지 (ssac `pkg/image`에서 옮김).

## 개요

입력은 원본 이미지 바이트(`[]byte`), 출력은 고정 규격으로 크롭·리사이즈한 PNG 바이트(`[]byte`)다. 상태도 외부 저장소 의존도 없다(저장은 `tangostd/file`·`tangostd/storage` 몫).

두 함수 모두 toulmin do 꼴(`func(ctx toulmin.Context, backing toulmin.Backing) error`)이다. 입력은 이름 붙은 in으로 받고, 출력은 호출 자리가 선언한 out으로 쓴다(`backing.Set`). TANGO 문서에서 부를 수 있는 함수 목록은 `Funcs`(toulmin.Registry)다.

| 함수 | 꼴 | in | out |
|---|---|---|---|
| `Thumbnail` | do | `data: "[]byte"` | `data: "[]byte"` (200x200 PNG) |
| `OgImage` | do | `data: "[]byte"` | `data: "[]byte"` (1200x630 PNG) |

이미지 처리는 [`github.com/disintegration/imaging`](https://github.com/disintegration/imaging)을 쓴다. 흐름:

1. `image.DecodeConfig`로 헤더의 크기를 먼저 읽어 4천만 픽셀(`maxPixels`)을 넘으면 디코드하지 않고 payload_too_large `*errors.ServiceError`를 돌려준다(압축 폭탄 방어). 그다음 `imaging.Decode` — PNG/JPEG/GIF 등 포맷 자동 감지
2. `imaging.Fill(src, W, H, imaging.Center, imaging.Lanczos)` — 비율을 지키며 중앙 기준 크롭·리사이즈
3. `imaging.Encode(..., imaging.PNG)` — 항상 PNG로 출력

## 공개 API

### Thumbnail (do)

이미지를 **200x200** 정사각형 썸네일로 크롭·리사이즈해 PNG로 쓴다.

- in `data` — 원본 이미지 바이트
- out `data` — PNG 바이트

### OgImage (do)

이미지를 **1200x630** OG 규격으로 크롭·리사이즈해 PNG로 쓴다.

- in `data` — 원본 이미지 바이트
- out `data` — PNG 바이트

에러(두 함수 같음): `data` 입력이 없거나 `[]byte`가 아님, `imaging.Decode` 실패(지원하지 않는 포맷·깨진 이미지), `imaging.Encode` 실패.

## 사용 예시

```go
raw, _ := os.ReadFile("photo.jpg")
ctx := toulmin.NewContext()

err := image.OgImage(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "data", Value: raw},
    toulmin.OutSpec{Name: "data", Path: []string{"og"}},
})
if err != nil { log.Fatal(err) }

err = image.Thumbnail(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "data", Value: raw},
    toulmin.OutSpec{Name: "data", Path: []string{"thumb"}},
})
if err != nil { log.Fatal(err) }

og, _ := ctx.Get("og")
_ = os.WriteFile("og.png", og.([]byte), 0o644)
```
