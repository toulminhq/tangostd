# file

파일/객체 저장소의 업로드, 다운로드, 삭제와 레코드 순회를 제공한다. 로컬 디스크와 AWS S3 두 백엔드를 `FileModel` 인터페이스로 추상화한다. ssac `pkg/file`을 toulmin rule/do 꼴로 옮겼다.

## 개요

TANGO 문서는 `Funcs`에 등록된 do `Upload`·`Download`·`Delete`·`Records`를 부른다. 네 do는 모두 `func(ctx toulmin.Context, backing toulmin.Backing) error` 꼴이며, 입력은 `backing`의 이름 붙은 in으로 받고 출력은 호출 자리가 선언한 out 경로에 `backing.Set`으로 쓴다. 오류를 돌려주면 업무가 멈춘다.

백엔드는 `FileModel` 인터페이스로 분리되어 있으며, 애플리케이션 부트스트랩에서 `file.Init(model)`을 호출해 패키지 기본 모델을 주입한다. 네 do는 이 기본 모델에 위임한다. Go `context.Context`는 `toulmin.GoContext(ctx)`로 얻는다(호스트가 요청 컨텍스트를 실어 보내면 그것, 아니면 `context.Background()`).

## do 함수 (`Funcs`)

| 이름 | in | out | 설명 |
|---|---|---|---|
| `Records` | `key: string`, `format: string`, 선택 입력 `header: bool`, `start: int64`, `end: int64` | `result: any` | 소비할 때 파일을 여는 일회용 레코드 스트림 |
| `Upload` | `key: string`, `body: string` | `key: string` | `body`를 `key`에 저장하고 `key`를 그대로 내보낸다 |
| `Download` | `key: string` | `body: string` | `key`의 내용을 문자열로 내보낸다. 파일/객체가 없으면 not_found `*errors.ServiceError`(아래)를 돌려준다 |
| `Delete` | `key: string` | — | `key`를 지운다. 이미 없는 파일이면 성공(HTTP 204) |

오류: 입력이 없거나 타입이 틀리면 오류. `Init` 전에(또는 `Init(nil)` 뒤에) 부르면 panic 대신 오류 `"file: model not configured (call file.Init first)"`. 백엔드 실패(디렉터리 생성, S3 PutObject/GetObject/DeleteObject 실패, 읽기 실패)는 그대로 전파. 단 삭제에서 없는 파일(로컬 `fs.ErrNotExist`, S3 NoSuchKey·404)은 오류가 아니다(`FileModel.Delete`도 같다). out 경로가 잘못되면 `backing.Set`의 오류.

`Download`의 "없음": 백엔드가 파일/객체가 없다고 알리면(로컬 `errors.Is(err, fs.ErrNotExist)`, S3 `*types.NoSuchKey` 또는 HTTP 404 응답 오류 — S3 `GetObject`는 없는 키에 404를 준다) `tangostd/errors`의 `ServiceError{Code: "not_found", Cause: err}`로 감싸 돌려준다. 원래 오류는 `Cause`로 남아 `errors.Is`/`errors.As`로 닿는다. 다른 오류는 그대로다.

```go
var se *errors.ServiceError // github.com/toulminhq/tangostd/go/errors
if err := file.Download(ctx, backing); stderrors.As(err, &se) && se.Code == "not_found" {
    // 없음
}
```

## Records로 파일 일부 읽기

`start`와 `end`는 헤더를 제외한 데이터 레코드 번호다. 1부터 시작해 양 끝을 포함한다. 생략하면 각각 첫 레코드와 파일 끝이다. 시작점까지 순차적으로 건너뛰고 종료점에서 멈춘다. 역순, 0 이하, 선언한 범위의 맥락 참조 누락은 오류다.

```go
ctx := toulmin.NewContext()
err := file.Records(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "key", Value: "products.csv"},
    toulmin.InSpec{Name: "format", Value: "csv"},
    toulmin.InSpec{Name: "header", Value: true},
    toulmin.InSpec{Name: "start", Value: int64(2)},
    toulmin.InSpec{Name: "end", Value: int64(5)},
    toulmin.OutSpec{Name: "result", Path: []string{"rows"}},
})
if err != nil { return err }
return tango.Each(ctx, "rows", "row", func(c toulmin.Context) error {
    row, _ := c.Get("row")
    fmt.Println(row)
    return nil
})
```

각 항목은 `map[string]any`다. `number`는 데이터 레코드 번호, `line`은 원본 시작 행 번호이며 둘 다 1부터 세는 int64다. `value`는 형식에 따라 달라진다.

- `text`는 줄바꿈을 제외한 문자열이다.
- `jsonl`은 한 줄에 JSON 값 하나를 읽으며 숫자는 `json.Number`로 유지한다.
- `tsv`는 탭으로 나누고 `csv`는 인용한 줄바꿈을 보존한다. 기본값은 문자열 슬라이스다. `header: true`면 첫 레코드의 열 이름을 키로 하는 맵을 반환한다. 빈 열 이름, 중복 열 이름, 헤더와 다른 열 개수는 오류다.

읽기 버퍼는 64 KiB이며, 줄바꿈을 포함한 논리 레코드 하나가 8 MiB를 넘으면 해당 위치에서 실패한다. 소비자는 동기적으로 `func(context.Context, func(any) error) error`를 한 번 호출한다. 정상 종료, 오류, 취소 시 원본을 한 번 닫는다. 사용자 정의 Model의 리더는 읽는 중에도 안전하게 닫혀야 하며 취소 시 대기 중인 읽기를 풀어야 한다. 다시 소비하려면 `Records`를 새로 호출한다.

대량 처리에는 `Each`를 사용한다. 스트림에 대한 Toulmin의 `All`과 `Any`는 모든 판정 근거를 보존하므로 65,536건, JSON으로 표현한 근거 합계 16 MiB까지 허용한다. 근거 인코딩 실패나 상한 초과 시 판정 전체가 실패한다. 이 수치는 Go 런타임의 실제 메모리 상한을 의미하지 않는다.

## 모델/인터페이스 (Go API)

| 이름 | 설명 |
|---|---|
| `FileModel` | 저장소 계약 인터페이스 |
| `Init(model FileModel)` | do가 쓰는 패키지 기본 모델을 설정한다 |
| `NewLocalFile(root string) FileModel` | 로컬 디스크 구현 |
| `NewS3File(client *s3.Client, bucket string) FileModel` | AWS S3 구현 |

`FileModel` 메서드:

| 메서드 | 시그니처 |
|---|---|
| Upload | `Upload(ctx context.Context, key string, body io.Reader) error` |
| Download | `Download(ctx context.Context, key string) (io.ReadCloser, error)` |
| Delete | `Delete(ctx context.Context, key string) error` |

### Local (`NewLocalFile`)

- 루트 디렉터리 `root` 아래 `key` 경로에 파일을 저장한다. 경로는 `os.Root`로 풀어서 루트 밖으로 나갈 수 없다.
- `key`는 루트 아래 상대 경로여야 한다(`filepath.IsLocal`). 절대 경로·`..`로 루트를 벗어나는 키·빈 키는 bad_request `*errors.ServiceError`다. 루트 안의 심볼릭 링크가 루트 밖을 가리켜도 오류다.
- Upload 시 루트와 중첩 디렉터리를 `0o755`로 자동 생성한다(`a/b/c/d.txt` 허용).
- Download는 `Root.Open`, Delete는 `Root.Remove`를 쓴다. 루트가 없으면 Download는 not_found, Delete는 성공이다.

### S3 (`NewS3File`)

- `github.com/aws/aws-sdk-go-v2/service/s3` 클라이언트와 버킷 이름을 주입받는다.
- Upload: `PutObject`, Download: `GetObject`(Body 반환), Delete: `DeleteObject`.
- S3 클라이언트 생성은 호출 측 책임(`config.LoadDefaultConfig` 등).

## 사용 예시

### 주입

```go
file.Init(file.NewLocalFile("/var/uploads"))
// 또는
file.Init(file.NewS3File(s3Client, "my-bucket"))
```

### Go에서 do 직접 호출

```go
func main() {
    file.Init(file.NewLocalFile("/var/uploads"))

    ctx := toulmin.NewContext()
    key := toulmin.InSpec{Name: "key", Value: "a/b/c.txt"}

    err := file.Upload(ctx, toulmin.Backing{key, toulmin.InSpec{Name: "body", Value: "hello"}})
    if err != nil { log.Fatal(err) }

    err = file.Download(ctx, toulmin.Backing{key, toulmin.OutSpec{Name: "body", Path: []string{"content"}}})
    if err != nil { log.Fatal(err) }
    content, _ := ctx.Get("content")
    fmt.Println(content)

    _ = file.Delete(ctx, toulmin.Backing{key})
}
```
