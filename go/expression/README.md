# expression

TANGO 조건식 규칙(`<조건> `이름` 이다`)이 하던 원자 판정을 rule 함수로 옮긴 패키지 (tango `pkg/eval` 조건식 평가기·`pkg/gen` `tangoCompareVal`에서 옮김).

## 컬렉션 판정

| Go RuleFunc | 입력 | 성립 조건 | Fact.Actual |
|---|---|---|---|
| `CountExceeds` | `value: any`, `max: int64` | 배열·슬라이스·맵의 원소 수가 음수 아닌 상한을 초과한다 | 실제 원소 수 |
| `HasDuplicates` | `list: any` | 문자열 배열·슬라이스에서 같은 값이 다시 나온다 | 처음 반복된 문자열 또는 nil |
| `HasKey` | `value: any`, `key: string` | 문자열 키 맵에 키가 있다. 값이 nil이나 false여도 성립한다 | 키 존재 여부 |

세 함수는 성립 시 +1, 불성립 시 −1과 함께 `toulmin.Fact`를 반환한다. 필수 입력이 없거나 잘못된 경우 −1과 오류를 반환한다. 타입이 있는 nil 맵·슬라이스는 빈 컬렉션으로 다룬다. 문자열은 공백과 대소문자를 보존하며 숫자로 변환하지 않는다. `HasDuplicates`는 모든 원소가 문자열인 `[]any`도 지원한다.

## 비교 규칙

판정은 세 층으로 나뉜다. 원자 판정은 이 패키지의 rule이, 조합(그리고·또는·부정·근거·반박·예외)은 사안이, 결론은 evaluate가 맡는다. 그래서 논리(`그리고`·`또는`·`다음 중`)는 함수가 없고, 경로 사슬(`` `a` 의 `b` ``)은 인자의 맥락 참조(`맥락[…]` → `toulmin.CtxRef`)가 대신한다.

아래 비교 규칙은 tango의 현재 비교 방식을 따른다. `EqualsIgnoreCase`·`NotEqualsIgnoreCase`만 tango에 없는 판정이다(`%v` 꼴을 `strings.EqualFold`로 비교하고, 앞뒤 공백은 떼지 않는다. 근거의 연산자는 `equals ignoring case`).

- 양쪽을 `fmt.Sprintf("%v", …)` 문자열로 바꿔 비교한다. 그래서 `int64(5)`는 `"5"`와 같고, `true`는 `"true"`와 같다.
- 크기 비교는 양쪽 `%v` 꼴을 `float64`로 읽는다. 어느 한쪽이라도 숫자로 읽히지 않거나 `NaN`·무한(`"NaN"`, `"Inf"` 문자열 포함)이면 성립하지 않는다.
- `nil`(타입 있는 nil 포인터·맵·슬라이스 포함)은 비어 있고 아무것과도 같지 않다. `nil`끼리도, 문자열 `"<nil>"`과도 같지 않다. 그래서 없는 소유자와 없는 사용자가 같다고 판정되지 않는다. `nil`은 어떤 목록에도 들지 않는다.
- 길이 0인 슬라이스·맵은 비어 있다. 쉼표 목록의 빈 항목은 건너뛴다(`""`는 `""`·`"a,,b"`에 들지 않는다).
- `IsIn`은 `list`가 배열이면 원소와 비교한다. `[]any`(TANGO 배열 리터럴)는 원소마다 `Equals`와 같은 규칙(`%v` 꼴이 같음 — `int64(2)`는 `["2"]` 안에 있다)으로, `[]string`은 `value`의 `%v` 꼴과 exact match한다. `StringList()`를 가진 값(`toulmin.StringListSpec`)도 원소와 exact match(대소문자·공백 구분, 쉼표도 데이터)한다. 그 밖이면 `list`의 `%v` 꼴을 쉼표로 나눠 앞뒤 공백을 떼고 비교한다.
- 부정형(`Not…`, `IsNot…`)은 tango의 `not`처럼 긍정형의 결과를 뒤집는다. `IsNotEmpty`만 tango의 기본 연산자 `is not empty`이고 결과는 `IsEmpty`의 반대와 같다.

| 함수 | tango 조건 (영어 / 한국어) | in |
|---|---|---|
| `IsEmpty` | `is empty` / `비어 있으면` | `value: any` |
| `IsNotEmpty` | `is not empty` / `비어 있지 않으면` | `value: any` |
| `Equals` | `equals` / `와 같으면` | `value: any`, `target: any` |
| `NotEquals` | `not … equals` / `같지 않으면` | `value: any`, `target: any` |
| `EqualsIgnoreCase` | (tango 연산자 아님) `Equals` 를 대소문자 무시(`strings.EqualFold`)로 | `value: any`, `target: any` |
| `NotEqualsIgnoreCase` | `EqualsIgnoreCase` 의 부정 | `value: any`, `target: any` |
| `IsIn` | `is in` / `중 하나면` | `value: any`, `list: any` |
| `IsNotIn` | `not … is in` / `중 하나가 아니면` | `value: any`, `list: any` |
| `IsGreaterThan` | `is greater than` / `보다 크면` | `value: any`, `target: any` |
| `IsNotGreaterThan` | `not … is greater than` / `보다 크지 않으면` | `value: any`, `target: any` |
| `IsLessThan` | `is less than` / `보다 작으면` | `value: any`, `target: any` |
| `IsNotLessThan` | `not … is less than` / `보다 작지 않으면` | `value: any`, `target: any` |
| `IsAtLeast` | `is at least` / `이상이면` | `value: any`, `target: any` |
| `IsNotAtLeast` | `not … is at least` / `이상이 아니면` | `value: any`, `target: any` |
| `IsAtMost` | `is at most` / `이하면` | `value: any`, `target: any` |
| `IsNotAtMost` | `not … is at most` / `이하가 아니면` | `value: any`, `target: any` |
| `IsTrue` | `` `x` `` (= `equals true`) / `` `x` 이면 `` | `value: any` |
| `IsNotTrue` | `` not `x` `` / `` `x` 이 아니고 `` | `value: any` |

모두 `func(ctx toulmin.Context, backing toulmin.Backing) (float64, any)`(rule)이고 `+1`(성립) 또는 `-1`(불성립)만 돌려준다. 근거는 tango 조건식의 witness와 같은 `toulmin.Fact{Where: "value", Expected: "<연산자> <우변>", Actual: <value 또는 nil>}`이다. 부정형도 근거를 뒤집지 않는다(tango `not`과 같다).

## 입력 빠짐과 타입

- `value`는 `toulmin.Backing.Get`으로 읽는다. `nil`(JSON `null`, DB NULL)도 이 규칙들이 판정하는 값이라서, nil을 오류로 거르는 `toulmin.Arg`를 쓰지 않는다.
- `value`가 없으면(InSpec이 없거나, 맥락 경로나 값 자리의 `CtxRef`가 가리키는 맥락 키가 없으면) tango의 "값 없음"과 같다. `IsEmpty`만 성립하고 다른 긍정형은 모두 불성립이다. 부정형은 그 반대라서 성립한다. `nil`도 판정 결과는 같다.
- `target`·`list`가 없으면 `nil`로 읽는다(`toulmin.OptArg`). tango도 우변이 풀렸는지 보지 않고 값만 쓴다.
- 입력은 모두 `any`로 받으므로 타입 오류는 없다. 타입이 다른 값은 `%v` 꼴로 비교된다.
- `target`·`list` 안에 든 `CtxRef`가 가리키는 맥락 키가 없으면 그 자리는 `nil`로 풀린다. `nil`은 비어 있고 아무것과도 같지 않다.

## 사용 예시

```markdown
- `신용 충분` 은 {value: 맥락["user"]["credit"], target: 650} 을 기준으로 하는 `expression`.`IsAtLeast` 쓰는 규칙이다
```

```go
verdict, evidence := expression.IsIn(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "value", Path: []string{"user", "grade"}},
    toulmin.InSpec{Name: "list", Value: toulmin.NewStringListSpec("grades", []string{"VIP", "GOLD"})},
})
// verdict == 1 → 성립, -1 → 불성립; evidence는 toulmin.Fact
```

## 외부 의존성

- `fmt`, `reflect`, `strconv`, `strings`, `math` (표준 라이브러리)

## CollectJudgment

`CollectJudgment`는 `graphs`에서 `name`으로 그래프를 찾고 `ground`에서 추적을 켜 한 번 평가한다.
`collect`는 `func(toulmin.Context, string, toulmin.Context, []toulmin.EvalResult, error) error` 형식이다.
업무 맥락, 이름, 측정 맥락, 판정 결과, 평가 오류를 받는다.
평가에 성공하면 결과 슬라이스에는 결론 한 건만 담는다. 결론 규칙이 비활성인 경우에도 판정값과 근거, 추적 기록을 보존한다. 평가에 실패하면 결과는 nil이고 평가 오류가 전달된다.
수집 함수가 nil을 반환하면 다음 업무를 진행한다. 등록되지 않은 그래프나 잘못된 인자는 즉시 오류로 반환한다.
