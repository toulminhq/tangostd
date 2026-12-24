# atomicfile

파일을 원자적으로 쓴다. 읽는 쪽이나 중간에 끊긴 뒤에 보이는 것은 옛 파일 아니면 새 파일 전체이고, 반쯤 쓴 파일은 보이지 않는다. 표준 라이브러리만 쓰는 평범한 Go API다. TANGDOWN에서 부르는 rule·do 함수가 아니므로 `Funcs`가 없다.

## 공개 API

- `WriteFile(path string, data []byte, perm fs.FileMode) error` — `data`를 통째로 `path`에 쓴다.
- `WriteFileAfter(path string, data []byte, perm fs.FileMode, before func() error) error` — 임시 파일을 다 쓰고 fsync한 뒤 `before`를 한 번 부르고, 성공했을 때만 `path`에 놓는다. `before`가 오류를 내면 `path`는 그대로이고 그 오류를 그대로 돌려준다. 임시 파일을 쓰지 못했으면 `before`를 부르지 않는다.

```go
err := atomicfile.WriteFile("out/report.tsv", data, 0o644)
```

내용이 디스크에 있을 때만 커밋하고, 커밋했을 때만 파일을 바꾸는 경우:

```go
committed := false
err := atomicfile.WriteFileAfter(path, data, 0o644, func() error {
    if err := tx.Commit(ctx); err != nil {
        return err
    }
    committed = true
    return nil
})
// err != nil && committed: 커밋은 됐으나 파일을 놓는 단계가 실패했다.
```

## 순서

1. 대상과 같은 폴더에 임시 파일 `.tmp-<난수>`를 만들어 내용을 다 쓰고, 권한을 맞추고, fsync하고, 닫는다.
2. (`WriteFileAfter`) `before`를 부른다.
3. 이름을 대상으로 바꾼다.
4. 폴더를 fsync한다. Windows와 폴더 fsync를 지원하지 않는 파일 시스템에서는 넘어간다.

## 보장하는 것

- 실패하면 원래 파일은 그대로이고 임시 파일을 지운다. 예외는 4번만 실패한 경우다. 이때 대상은 이미 새 내용이고, 오류 문구가 그렇게 말한다.
- 대상이 이미 있는 일반 파일이면 그 권한(`rwx` 비트)을 유지하고 `perm`은 쓰지 않는다. 없으면 `perm` 그대로다. umask는 적용하지 않는다.
- 임시 이름은 숨김이고 고유하며 대상의 확장자로 끝나지 않는다. 같은 대상에 동시에 써도 임시 파일이 부딪히지 않고, 폴더를 훑는 도구가 문서로 보지 않는다.

## 하지 않는 것

- 잠그지 않는다. 동시에 쓰면 마지막에 이름을 바꾼 쪽이 남는다.
- 폴더를 만들지 않는다. 필요하면 먼저 `os.MkdirAll`을 부른다.
- 프로세스가 강제로 끝나면 `.tmp-*`가 남을 수 있고, 다음 쓰기가 이를 지우지 않는다.
- 심볼릭 링크를 따라가 쓰지 않는다. 링크가 새 일반 파일로 바뀌고 가리키던 파일은 그대로다. 권한은 가리키던 파일의 것을 쓴다.
- 소유자, ACL, 확장 속성, 하드 링크는 유지하지 않는다.
- 폴더를 열 수 없으면(읽기 권한 없음) 쓰기 전에 오류를 낸다. Windows는 예외다.
- 파일마다 fsync하므로 작은 파일을 많이 쓰면 `os.WriteFile`보다 훨씬 느리다.
- Windows에서의 실행은 확인하지 않았다(미확인). 빌드만 확인했다.
