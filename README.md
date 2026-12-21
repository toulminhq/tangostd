# tangostd

[![version](https://img.shields.io/badge/version-v1.0.1-blue)](https://github.com/toulminhq/tangostd/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow)](https://opensource.org/licenses/MIT)

[한국어 문서](README.ko.md)

TANGO 표준 함수 패키지. [toulmin](https://github.com/toulminhq/toulmin) 엔진 위에서 TANGO 업무 문서가 부르는 rule·do 함수와 그 Go API를 모았다. 엔진 코어(`toulmin` 패키지)는 toulmin 저장소에 남아 있다.

- 모듈: `github.com/toulminhq/tangostd/go`
- Go 패키지는 `go/` 폴더 바로 아래에 있다. 예: `github.com/toulminhq/tangostd/go/expression`. 다른 언어 구현은 `ts/`·`py/`·`c/`·`rust/` 폴더에 둔다. 실행 의존성은 언어별 README에 적는다.
- toulmin `go/pkg/`(커밋 `10d098f`)에서 옮겼다.

TANGO 문서는 `tangostd/<패키지>`를 쓴다. Go 생성기는 아래 표에 따라 `github.com/toulminhq/<모듈>/go/<패키지>`로 변환한다. Go 소스 분석은 별도 라이브러리 `tangoast/go`가 담당한다.

| Go module | Packages |
|---|---|
| tangostd | expression, diagnostic, text, errors, image |
| tangoast | source |
| tangomodel | file, storage, session, cache, pgtypex |
| tangoauth | auth, authz, mfa, crypto, redact |
| tangoweb | response, client, pagination |
| tangobiz | approve, moderate, price, policy, state, feature |
| tangoinfra | google, mail, queue, config |

## Go 사용 예

Go 1.27.5로 빈 상위 폴더에서 시작한다. 아래 워크스페이스는 로컬 엔진을 사용한다.

```sh
git clone https://github.com/toulminhq/toulmin.git
git clone https://github.com/toulminhq/tangostd.git
go work init ./toulmin/go ./tangostd/go
cd tangostd/go
go test ./expression -run '^TestIsGreaterThan$'
```

같은 모듈에서 실행할 수 있는 예제다.

```go
package main

import (
    "fmt"
    "github.com/toulminhq/tangostd/go/expression"
    "github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func main() {
    verdict, _ := expression.IsGreaterThan(toulmin.NewContext(), toulmin.Backing{
        toulmin.InSpec{Name: "value", Value: int64(701)},
        toulmin.InSpec{Name: "target", Value: int64(700)},
    })
    fmt.Println(verdict) // 1
}
```

## 함수 규격

이 아래 모든 패키지의 rule·do 함수는 이 규격을 따른다. 새 함수도 같다.

| 종류 | 시그니처 | 하는 일 |
|---|---|---|
| rule | `func(ctx toulmin.Context, backing toulmin.Backing) (float64, any)` | 판정만 한다. 맥락을 읽기만 하고 쓰지 않는다. 판정값은 [-1, 1](양수 = 성립), 둘째 값은 근거(evidence) |
| do | `func(ctx toulmin.Context, backing toulmin.Backing) error` | 실행한다. 선언한 출력만 맥락에 쓴다. 실패는 `error` |

- **입력**: 필수는 `toulmin.Arg[T](ctx, backing, "이름")`(없음·경로 없음·풀리지 않는 `CtxRef`·nil은 오류), 선택은 `toulmin.OptArg[T]`(없음·nil은 0값). nil이 뜻 있는 값인 필수 입력(`expression.Equals`·`IsEmpty` 같은 비교 피연산자)은 `Backing.Get`으로 읽는다. 값은 `InSpec{Name, Value}`로 오고, 맥락 참조(`InSpec{Path}`, 값 안 어디든 `toulmin.CtxRef{Path}`)는 읽는 시점에 풀린다.
- **출력**: `backing.Set(ctx, "이름", v)`. 실제 맥락 경로는 호출하는 쪽의 `OutSpec{Name, Path}`가 정한다.
- **맥락 키를 하드코딩하지 않는다.** 모든 입출력은 backing으로 받는다. 예외는 `response` 패키지 함수가 `"response"`(`response.CtxKey`)에 쓰는 것뿐이다.
- **등록**: 패키지마다 `var Funcs = toulmin.Registry{"F": {Fn: F, Usage: …}}` 하나(R1·R3). export한 rule·do는 모두 `Funcs`에 있어야 하고, `Funcs`에 있는 것만 TANGO에서 부를 수 있다(R2, `Registry.Check`가 검사).
- **Usage**: YAML `in:`/`out:`에 이름 → Go 타입. 이름은 소문자 kebab-case(`password-hash`). `in:`에 `"*": any`(`toulmin.WildcardName`) 하나만 두면 아무 입력 이름이나 받는다.
- **값 반환 함수 `(any, error)`는 쓰지 않는다.** 결과는 do의 출력으로 낸다. rule은 `(float64, any)`다.

## Go 구현과 다른 언어

Go의 업무별 패키지는 위 표의 저장소로 분리됐다. 다른 언어의 패키지 구성은 해당 언어 문서를 확인한다.

[expression](go/expression/README.md) · [diagnostic](go/diagnostic/funcs.go) · [errors](go/errors/README.md) · [image](go/image/README.md) · [text](go/text/README.md)

[C](c/README.md) · [Python](py/README.md) · [Rust](rust/README.md) · [TypeScript](ts/README.md) · [TANGO](tango/stddemo/)

Go 패키지는 데이터베이스에 직접 접근하지 않는다. 데이터 조회는 호출 측 모델이 담당한다.

## 기여자

[박준우](https://github.com/park-jun-woo)가 설계와 개발을 주도하고, [OpenAI Codex](https://github.com/codex)와 Claude가 구현과 문서 작성에 참여했다.

## 라이선스

[MIT](LICENSE) · [NOTICE](NOTICE) · [Python notices](py/NOTICE)
