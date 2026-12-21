# 제목 누락 진단

호스트는 YAML 목록 `catalog`와 해당 목록의 `code`, 검사할 `title`을 제공한다. 목록 항목에는 code, severity, summary가 필요하다. 실행 후 `findings`에서 진단을 읽는다.

## tangdown:주제
- 이 문서는 `stddemo` 의 `Diagnostic` 이다

## tangdown:참조
- `diagnostic` 는 `tangstd/diagnostic` 에서 참조한다
- `expression` 는 `tangstd/expression` 에서 참조한다

## tangdown:규칙
- `빈제목` 은 {value: 맥락["title"]} 을 기준으로 하는 `expression`.`IsEmpty` 쓰는 규칙이다

## tangdown:사안
- `제목누락` 의 경우에
  1. `빈제목` 은 일반 규칙이다

## tangdown:업무
- `CheckTitle` 을 한다면
  1. {catalog: 맥락["catalog"]} 로 `diagnostic`.`Begin` 해서 {codes: 맥락["codes"], findings: 맥락["findings"]} 에 쓴다
  2. `제목누락` 이면 {code: 맥락["code"], result: 판정["제목누락"], catalog: 맥락["codes"], findings: 맥락["findings"]} 로 `diagnostic`.`FromJudgment` 한다
