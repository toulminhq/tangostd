# tangstd — Python

Go 표준 함수 모음 tangstd(`../go`)의 Python 이식판입니다.
[tangine](https://github.com/park-jun-woo/tangine) Python 엔진을 사용합니다. 버전 0.10.0.

## 설치

개발 시 로컬 tangine(`../../tangine/py`)을 참조합니다.

```sh
pip install -e ../../tangine/py -e .
```

테스트는 설치 없이 실행합니다. `pyproject.toml`이 `src`와 로컬 tangine 소스를
탐색 경로에 추가합니다.

```sh
python -m pytest -q
```

## 업무

업무 판단은 [공통 TANGDOWN 예제](https://github.com/tangine/tangbiz/tree/main/tangdown/bizdemo)를 참고하세요.
각 사안의 결론은 하나입니다. 가격 계산에는 CalculateDiscount,
SumDiscounts, CapDiscount를 씁니다. ClassificationExceeds에는 범주와 임계값을 전달합니다.
세션 Get은 found와 value를 함께 반환합니다.

## 사용법

Go 패키지에 대응하는 동명의 모듈이 있습니다(`tangstd.expression`,
`tangstd.auth` 등). 규칙과 동작은 Go와 같이 `(ctx, specs)`를 받습니다.
Python 함수명은 Go 이름을 snake_case로 바꿉니다. 각 모듈의 `Funcs`는
Go 이름과 Usage 문자열을 유지하므로 TANGDOWN 문서의 호출명은 같습니다.

```python
from tangine import InSpec, MapContext, OutSpec, Specs
from tangstd import expression, text

ctx = MapContext()
verdict, _ = expression.is_empty(ctx, Specs([InSpec("value", value="")]))   # 1.0 with a Fact as evidence

text.generate_slug(ctx, Specs([InSpec("text", value="Hello World"), OutSpec("slug", ["slug"])]))
ctx.get("slug")  # "hello-world"

expression.Funcs["IsEmpty"].fn is expression.is_empty  # True
```

## Go와의 차이

- 오류는 예외로 발생합니다. 동작은 `None`을, 규칙은 `(verdict, evidence)`를 반환합니다. 입력 오류는 근거로 전달합니다.
- `None`만 nil로 봅니다. `json.Number`는 `str`, Go 정수형은 모두 `int`에 대응합니다.
- 구조체 필드는 snake_case입니다. 맥락 경로에서 객체에 접근할 때 Python 속성명을 씁니다.
- Go `context.Context`에 대응하는 인자는 모델과 백엔드에서 받지 않습니다. `queue.start`는 `threading.Event`를 받고 `queue.with_tx`는 tangine 맥락을 감쌉니다.
- `mail` 템플릿은 Go 문법(`{{.name}}`) 대신 Jinja2 문법(`{{ name }}`)을 씁니다.
- Usage의 Go 타입명(`int64`, `time.Time` 등)은 Python의 `int`, `datetime` 등에 대응합니다.

`authz.Check`는 `authz.init(rule, ownerships)`로 등록한 신뢰 규칙에 원래 맥락과 specs를 전달합니다. 오류 없는 +1만 접근을 허용합니다. `MatchesPattern`은 google-re2를 사용합니다.

## 이식하지 않은 기능

- `pgtypex`는 Go 생성 코드용 pgx 값 변환 도구이며 규칙이나 동작이 없습니다.
- net/http 및 gin 관련 기능
  - `policy.Guard`, `GuardDebug`, `ContextFunc`, `RequestContext`
  - `feature.Inject`, `Require`, `ActiveFeatures`
  - `moderate.Guard`, `ExtractFunc`
  - auth의 쿠키 도구

## 라이선스

MIT. [`LICENSE`](LICENSE)와 [`NOTICE`](NOTICE)를 참고하세요.
