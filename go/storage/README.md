# storage

S3 호환 스토리지(AWS S3, MinIO 등)에 대한 Presigned URL / Upload / Delete 패키지. ssac `pkg/storage`를 toulmin rule/do 꼴로 옮겼다.

## 개요

TANGO 문서는 `Funcs`에 등록된 do `PresignURL`·`UploadFile`·`DeleteFile`을 부른다. 세 do는 모두 `func(ctx toulmin.Context, backing toulmin.Backing) error` 꼴이며, 입력은 `backing`의 이름 붙은 in으로 받고 출력은 호출 자리가 선언한 out 경로에 `backing.Set`으로 쓴다. 오류를 돌려주면 업무가 멈춘다.

`tangostd/file`과 달리 기본 모델을 주입받지 않고, 매 호출마다 입력(`endpoint`/`region`)으로 S3 클라이언트를 새로 만든다. Go `context.Context`는 `toulmin.GoContext(ctx)`로 얻어 클라이언트 설정과 S3 호출에 쓴다.

`endpoint`가 없거나 비어 있으면 AWS 기본 엔드포인트를 쓰고, MinIO 등 사용자 지정 엔드포인트를 주면 `UsePathStyle=true`로 동작한다. 인증은 AWS SDK 기본 체인(`config.LoadDefaultConfig`)을 따른다.

## do 함수 (`Funcs`)

### `PresignURL`

서명된 GET URL을 발급한다.

| 이름 | 방향 | 타입 | 설명 |
|---|---|---|---|
| `bucket` | in | string | 버킷 이름 |
| `key` | in | string | 객체 키 |
| `expires-in` | in (선택) | int64 | 만료 시간(초). 없거나 `<=0`이면 3600 |
| `endpoint` | in (선택) | string | 사용자 지정 엔드포인트 |
| `region` | in | string | AWS 리전 |
| `url` | out | string | presigned URL |

오류: 입력 누락·타입 오류, 클라이언트 설정 실패, `PresignGetObject` 실패, out 경로 오류.

### `UploadFile`

바이트 데이터를 S3에 올린다.

| 이름 | 방향 | 타입 | 설명 |
|---|---|---|---|
| `bucket` | in | string | 버킷 이름 |
| `key` | in | string | 객체 키 |
| `data` | in | []byte | 올릴 바이트 |
| `content-type` | in | string | MIME 타입(`image/png` 등) |
| `endpoint` | in (선택) | string | 사용자 지정 엔드포인트 |
| `region` | in | string | AWS 리전 |
| `url` | out | string | 올린 객체 URL |

`url`은 `endpoint`가 없으면 `https://<bucket>.s3.<region>.amazonaws.com/<key>`(virtual-hosted), 있으면 `<endpoint>/<bucket>/<key>`(path style).

오류: 입력 누락·타입 오류, 클라이언트 설정 실패, `PutObject` 실패, out 경로 오류.

### `DeleteFile`

S3 객체를 지운다.

| 이름 | 방향 | 타입 | 설명 |
|---|---|---|---|
| `bucket` | in | string | 버킷 이름 |
| `key` | in | string | 객체 키 |
| `endpoint` | in (선택) | string | 사용자 지정 엔드포인트 |
| `region` | in | string | AWS 리전 |

오류: 입력 누락·타입 오류, 클라이언트 설정 실패, `DeleteObject` 실패. 이미 없는 객체(NoSuchKey·404)는 성공(HTTP 204).

## 내부 구현

공개 Go API(인터페이스·Init)는 없다. 내부 클라이언트 팩토리만 있다.

| 함수 | 설명 |
|---|---|
| `newS3Client(ctx, endpoint, region)` | `*s3.Client` 생성. `endpoint != ""`이면 `BaseEndpoint`와 `UsePathStyle=true` 적용 |

- 자격 증명: `config.LoadDefaultConfig(ctx, ...)` — 환경 변수 / IAM 역할 / `~/.aws/credentials` 등 SDK 기본 체인
- 리전: `region` 입력으로 명시
- 엔드포인트: 비면 AWS S3, 값이 있으면 path style — MinIO, LocalStack, Cloudflare R2 등

호출마다 독립적으로 클라이언트를 만들므로 생성 비용이 매번 든다.

## 사용 예시 (Go에서 do 직접 호출)

```go
ctx := toulmin.NewContext()
bucket := toulmin.InSpec{Name: "bucket", Value: "uploads"}
key := toulmin.InSpec{Name: "key", Value: "avatars/u1.png"}
region := toulmin.InSpec{Name: "region", Value: "ap-northeast-2"}

err := storage.PresignURL(ctx, toulmin.Backing{
    bucket, key, region,
    toulmin.InSpec{Name: "expires-in", Value: int64(900)},
    toulmin.OutSpec{Name: "url", Path: []string{"signed-url"}},
})
if err != nil { log.Fatal(err) }
url, _ := ctx.Get("signed-url")
fmt.Println(url)

err = storage.UploadFile(ctx, toulmin.Backing{
    bucket, key, region,
    toulmin.InSpec{Name: "data", Value: pngBytes},
    toulmin.InSpec{Name: "content-type", Value: "image/png"},
    toulmin.OutSpec{Name: "url", Path: []string{"object-url"}},
})
```
