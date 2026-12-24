# diagnostic

진단 모델과 진단 코드 목록(`codes.yaml`) 도구, 그리고 TANGDOWN 문서가 부르는 진단 함수를 한곳에 둔다. 모듈 `github.com/tangine/tangstd/go`, 패키지 `github.com/tangine/tangstd/go/pkg/diagnostic`.

## 변경이력

- 2026-12-24: 진단 모델을 이 패키지 하나로 통일. yongolcore `pkg/diagnostic`, stml의 사본, tangcore `custom`의 사본을 없애고 여기로 모았다. tangcore `diag`(TANGDOWN 문서 진단)도 이 `Diagnostic`을 쓴다. `Begin`·`FromJudgment`·`Report`가 주고받는 목록은 `*[]Diagnostic`이다(출력은 그대로).

## 역할

파서·검증기·교차 검증·코드 생성 단계가 함께 쓰는 진단 한 건의 꼴. `error` 대신 `[]Diagnostic`에 모아 끝까지 검사하고 한꺼번에 보고한다.

진단 코드 상수(`FTP-001`, `TSV-011`, `TGV-041` …)와 그 뜻은 이 패키지에 두지 않고 코드를 가진 패키지에 둔다. 이 패키지는 꼴과 도구만 정한다.

## TANGDOWN 함수 (`Funcs`)

| 함수 | 종류 | 입력 → 출력 |
|---|---|---|
| `Begin` | do | `catalog`(YAML 목록: code, severity, summary, message) → `codes`(코드별 색인), `findings`(빈 `*[]Diagnostic`) |
| `FromJudgment` | do | `result`(판정 기록), `code`, `catalog`(= `codes`), `findings`, 선택 `subject`·`facts`·`items` → 판정이 성립하면 `findings`에 진단을 더한다. `Pos.File`은 대상(subject), `Level`은 목록의 severity 그대로, `Message`는 목록의 message(`text/template`) 또는 summary |
| `Report` | do | `findings`, `level`, 선택 `format` → 표준 출력에 `[수준] 코드: 문구 (대상)` 줄과 요약 줄, `format`이 `json`이면 `File`·`Rule`·`Level`·`Message` 배열. `count`에 `level`과 같은 수준의 개수 |

목록의 severity는 문서가 정한 글자 그대로 `Level`에 담긴다(`check`·`lint`가 아닐 수 있다). `Report`의 `level`과 글자가 같은 것만 센다.

## 진단 코드 형식

진단 코드는 두 꼴이다.

- **단독 코드** `<두 글자><P|V|L|C>-<세 자리 번호>`(정규식 `^[A-Z]{2}[PVL]-\d{3}$`, `C`는 `YG`에만: `^YGC-\d{3}$`). 예: `FTP-001`, `MFV-012`, `CSL-001`, `YGC-001`.
- **교차 코드** `<두 SSOT 네 글자><V|L>-<세 자리 번호>`(정규식 `^[A-Z]{4}[VL]-\d{3}$`). 두 SSOT 사이의 교차 규칙이다. 네 글자는 두 SSOT의 두 글자를 패키지 폴더 `pkg/<aa>-<bb>`의 순서대로 이어 붙인 것이다. 예: `FTOAV-001`(Features ↔ OpenAPI), `CSSTL-002`(Style ↔ STML). 교차 검사는 파싱하지 않으므로 `P`가 없고, `C`도 없다.

코드의 **SSOT 접두사**는 종류 글자 앞의 글자 전부다(`FTP-001` → `FT`, `FTOAV-001` → `FTOA`). 접두사로 SSOT를 가를 때는 이것이 정확히 같은지 본다. 앞 두 글자만 보거나 문자열 접두사(`strings.HasPrefix(code, "FT")`)로 보면 교차 코드 `FTOAV-001`이 Features 단독 진단으로 잘못 세어진다.

| 글자 | 뜻 | `Level` |
|---|---|---|
| `P` | 파싱. 읽기·문법 오류, 파서가 거부하거나 무시한 입력 | `check` |
| `V` | 검증. 단독 의미 규칙 위반 | `check` |
| `L` | 린트. 권고 | `lint` |
| `C` | CLI. yongl 명령줄을 잘못 부름(모르는 명령, 인자·플래그, 모르는 코드). specs 파일의 문제가 아니다 | `check` |

- 글자와 `Level`은 항상 일치한다. 규칙의 수준이 바뀌면 코드도 바뀐다.
- 번호는 SSOT(교차 코드는 SSOT 짝)·글자마다 `001`부터 매긴다.
- 두 글자: `FT` Features, `MF` Manifest, `HU` Hurl, `OA` OpenAPI, `PG` DDL, `MO` Models(sqlc 쿼리), `CS` Style, `ST` STML, `TS` 사용자 Go 코드(`yongol/internal`, tangstd·커스텀 함수), `YG` yongol 자체, `TG` TANGDOWN 엔진. `YG`의 `YGP`·`YGV`·`YGL`은 TANGDOWN yongol 프로파일 규칙이고, `YGC`는 yongl 명령줄 자체(SSOT 아님)로 `cmd/yongl/codes.yaml`에 있다.
- TANGDOWN 엔진 진단은 tangdown가 낸 규칙별 코드(`TGP-020`, `TGV-030`, `TGL-005` 꼴)를 그대로 쓴다. 같은 꼴이라 예외가 없다. 이 코드들은 yongol `codes.yaml`에 없고 tangdown 저장소 `DIAGNOSTICS.ko.md`가 설명한다.

각 SSOT 패키지와 교차 패키지는 시험에서 자기 코드 전부를 `CheckCode`로 확인한다.

## 공개 구조체

| 타입 | 설명 |
|---|---|
| `Pos` | 원문 위치. `File`, `Line`, `Col`. 줄·열은 1부터, 0은 모름(파일 전체 문제는 `Line` 0, 줄만 아는 문제는 `Col` 0) |
| `Diagnostic` | 단일 진단. `Pos`(임베드), `Phase`, `Level`, `Code`(규칙 ID), `Message`(무엇이 잘못되었는지 — 코드를 되풀이하지 않는다), `Advice`(어떻게 고치는지 — 빈 문자열이면 출력 시 숨김), `Basis`(규칙 판정 근거 trace, 문자열만. 단순 규칙은 비움), `OperationID`(교차 규칙이 채움, 단일 레이어 규칙은 비움) |
| `CodeInfo` | `codes.yaml` 항목 하나. `Code`, `Name`(Go 상수 이름, 기본 `Code`+코드에서 `-` 뺀 것), `Level`(YAML에 적지 않고 코드 글자에서), `Summary`(한 줄), `Legacy`, `Explain`, `Example`(`Bad`·`Good`), `Fix`, `Retired`(번호만 남기고 상수 없음), 규칙 메타 `Invariant`(반박하는 불변식), `Why`(판정 경로를 고른 이유), `Except`(면제 조건 이름 목록), `Supersedes`(이 규칙이 서 있는 동안 가리는 코드 목록), `Basis`(규칙의 근거). 규칙 메타는 모두 선택이고 이 패키지는 읽어서 담기만 한다(뜻은 규칙을 가진 패키지가 정한다) |

## 공개 enum 타입

| 타입 | 상수 | 설명 |
|---|---|---|
| `Phase` (string alias) | `PhaseParse` (`"parse"`), `PhaseValidate` (`"validate"`) | 진단을 발생시킨 단계. 모르면 빈 값 |
| `Level` (string alias) | `LevelCheck` (`"check"`), `LevelLint` (`"lint"`) | check는 생성을 막는다(만든 코드가 빌드되지 않거나 선언대로 동작하지 않음). lint는 권고이고 생성을 막지 않는다 |

### 레거시 Level 대응

| 레거시 | 지금 |
|---|---|
| `LevelError` (`"ERROR"`) | `LevelCheck` (`"check"`) |
| `LevelWarning` (`"WARNING"`) | `LevelLint` (`"lint"`) |

## 열 단위

`Col`은 모든 SSOT에서 **줄 첫 바이트부터 센 바이트 수**(1부터)다. go/token과 같다. 다른 단위를 주는 파서는 `Pos`를 만들기 전에 바꾼다.

| 출처 | 원래 단위 | 바꾸는 곳 |
|---|---|---|
| yaml.v3 (`manifest`, `openapi`) | 줄 안 문자 수 | `ByteCol` |
| pg_query 커서 (`postgres`) | 파일 첫머리부터 문자 수 | `postgres`의 `runeOffsetToByte` |
| hurl 파서 | 바이트 | 그대로 |
| go/parser·go/token (tangcore `custom`) | 바이트 | 그대로 |
| tangcore `diag`(TANGDOWN 문서) | 바이트 | 그대로 |

## 공개 함수

| 함수 | 설명 |
|---|---|
| `(Diagnostic) String()` | `file:line:col: CODE [level]: message`. 모르는 줄·열은 0으로 찍는다. Phase·Advice·Basis·OperationID는 보고서 포맷터가 다룬다 |
| `Compare(a, b)` | 정렬 순서: 파일, 줄, 열, 코드. `cmp.Compare`처럼 음수·0·양수 |
| `Sort(diags)` | `Compare`로 안정 정렬(같은 키는 원래 순서). 결정적 출력용 |
| `Generable(diags)` | check 진단이 하나도 없으면 true. lint는 생성을 막지 않는다 |
| `Equal(a, b)` | 모든 필드 비교. `Basis`가 슬라이스라 `Diagnostic`은 `==`로 비교할 수 없다 |
| `CodeLevel(code)` | 코드의 종류 글자가 요구하는 수준(`P`·`V`·`C` → check, `L` → lint). 단독·교차 꼴 어느 것도 아니면 `ok` false |
| `CheckCode(code, level)` | 코드 형식이 틀리거나 글자와 `level`이 어긋나면 오류. 패키지 시험이 자기 코드 전부에 부른다 |
| `ByteCol(src, line, col)` | 줄 안 문자 단위 열을 바이트 단위 열로. 줄 끝 너머는 1바이트씩 센다. 모르는 위치(줄·열 < 1)는 그대로 |

## 비고

`Phase` / `Level` 모두 `type X string` alias 라 `string(PhaseParse)` 왕복 변환이 가능하다. 리포트용 패키지는 따로 없다. 이 패키지는 진단 한 줄 꼴(`Diagnostic.String`)과 순서(`Sort`·`Compare`)까지만 정하고, 진단 목록을 찍는 일(줄 꼴과 그 아래 fix·basis 줄, 요약 줄 `check n, lint m`, `--json`의 JSON 배열)은 각 CLI가 한다(yongl은 `printDiagnostics`, tangdown은 `check` 패키지). TANGDOWN 문서에서 부르는 `Report`는 아래 "TANGDOWN 함수" 절의 꼴로 찍는다.

## 진단 코드 SSOT: `codes.yaml`

각 SSOT 패키지는 자기 진단 코드 전부를 패키지 루트 `codes.yaml`에 적는다(코드, 상수 이름, 요약, 레거시 이름, 설명, 예시, 고치는 법, 은퇴). 규칙을 가진 패키지는 규칙 메타(`invariant` 불변식, `why` 경로 이유, `except` 면제 조건 목록, `supersedes` 가리는 코드 목록, `basis` 근거)도 같은 항목에 적어 `codes.yaml`을 규칙 정보의 유일한 원본으로 삼을 수 있다(manifest가 그렇다). 모두 선택이고 없으면 빈 값이다. 수준은 적지 않는다(코드 글자가 정한다).

| 함수 | 하는 일 |
|---|---|
| `ParseCodes(data)` | 엄격 읽기(모르는 키 오류). 수준·기본 상수 이름을 채우고 형식(`CheckCode`)·중복 코드·중복 이름·Go 식별자·요약 한 줄을 검사 |
| `MustParseCodes(data)` | 패키지에 묻힌(`go:embed`) codes.yaml용. 오류면 panic |
| `GenerateCodes(pkg, infos)` | `codes_gen.go` 내용: 살아 있는 코드마다 상수 하나(주석 = 요약), gofmt |
| `CheckCodeUse(infos, dirs...)` | 손으로 쓴 Go 파일(시험·`_gen.go` 제외)이 살아 있는 상수를 모두 쓰는지, 코드 꼴 문자열 리터럴을 쓰지 않는지(상수를 써야 한다). 패키지 시험이 부른다 |

`codes_gen.go`는 `GenerateCodes`가 만든다. 이를 부르는 명령은 아직 없다(나중에 `yongl gen`에서 생성 명령을 한꺼번에 설계한다). 생성물은 const만 있는 파일이라 filefunc 주석이 필요 없다(제외가 아니라 규칙에 맞는 생성). 각 패키지 시험이 `GenerateCodes` 결과와 `codes_gen.go`가 같은지 확인한다.
