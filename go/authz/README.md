# authz

OPA(Open Policy Agent) 정책 기반 인가 검사 패키지. ssac `pkg/authz`를 toulmin rule 꼴로 옮긴 것이다.

## 개요

앱 부팅 시 `Init`으로 OPA Rego 정책 파일과 `OwnershipMapping` 목록을 프로세스 전역에 로드한 뒤, 업무 단계마다 rule `Check`로 action/resource/claim 기반 인가를 평가한다. `Check`는 판정만 하므로 rule이다: 허용이면 `+1`, 거부·평가 실패면 `-1`이고 그 근거(evidence)는 실패 원인 `error`다.

리소스 소유자 정보(`data.owners`)는 호출자가 미리 조회해 `owners` 입력으로 넣는다. 이 패키지는 DB에 접근하지 않는다. 정책은 "이 리소스의 owner == claims.user_id" 같은 조건을 선언적으로 쓸 수 있다.

## 초기화 흐름

1. 앱 시작 시 `authz.Init(policyPath, ownerships)` 1회 호출.
2. `Init`은 `ownerships`를 저장하고, `policyPath`(비었으면 `OPA_POLICY_PATH` 환경변수)의 Rego 정책 파일을 읽어 전역 정책으로 둔다.
3. `DISABLE_AUTHZ=1`이면 정책 로딩을 건너뛴다(테스트/로컬 개발용). 이때 `Check`도 항상 `+1`이다.
4. 업무 단계에서 `Check`를 부른다 → `owners`를 OPA `data.owners`로, 나머지 입력을 `input`으로 넣고 `data.authz.allow`를 평가한다.

## TANGO 함수 (`Funcs`)

### Check (rule)

| in | 타입 | 필수 | 설명 |
|---|---|---|---|
| `action` | string | 예 | OPA `input.action` — 수행할 동작 이름 |
| `resource` | string | 예 | OPA `input.resource` — 리소스 종류 |
| `resource-id` | string | 아니오 | OPA `input.resource_id` — 리소스 PK(문자열) |
| `claim` | any | 아니오 | OPA `input.claims`. OPA가 JSON으로 직렬화하므로 JSON 태그로 rego 키를 정한다. 없거나 nil이면 빈 map |
| `owners` | map[string]map[string]any | 아니오 | OPA `data.owners`. `owners[resource][resourceID] = ownerID`. 소유자 id는 원래 Go 타입(int64/uuid/string) 그대로 rego에 들어간다. 없거나 nil이면 빈 map |

out 없음. OPA 평가에 쓰는 Go context는 `toulmin.GoContext(ctx)`다(호스트가 요청 context를 실어 보내면 취소가 전파된다).

판정:

| 조건 | 값 | 근거 |
|---|---|---|
| `DISABLE_AUTHZ=1` | +1 | nil |
| 정책이 허용(`data.authz.allow == true`) | +1 | nil |
| `Init` 미호출(정책 없음) | -1 | `authz not initialized` |
| 입력 누락·타입 오류 | -1 | toulmin 입력 오류 |
| OPA 평가 실패 | -1 | `OPA eval failed: <wrapped>` |
| `data.authz.allow`가 없거나 bool이 아니거나 false | -1 | `forbidden` |

판정은 toulmin 그래프(`newAuthzGraph`)다. 일반 규칙 `denyByDefault`(기본 거부)를 반박 규칙 `policyAllows`(OPA 평가)가 공격하고, 예외 `authzDisabled`(`DISABLE_AUTHZ=1`)가 무효로 한다. 기본 거부가 이기지 못하면 `+1`, 이기면 `-1`이고 근거는 `policyAllows`의 근거(위 표의 오류)다.

`@error 403` — 업무 흐름에서 `-1`이면 403으로 응답한다.

## Go API

### Init

`func Init(policyPath string, ownerships []OwnershipMapping) error`

- `ownerships`를 항상 저장한다.
- `DISABLE_AUTHZ=1` → 정책 로딩 생략 후 nil.
- `policyPath`가 비었으면 `OPA_POLICY_PATH`를 쓴다. 둘 다 없으면 에러.
- 정책 파일 읽기 실패 → 에러.

### Ownerships

`func Ownerships() []OwnershipMapping` — `Init`에 넘긴 매핑을 돌려준다. 검증기·코드젠이 필요한 owner-lookup 쿼리를 나열할 때 쓴다.

### OwnershipMapping

`@ownership` 주석에서 파생된 리소스-테이블 매핑 구조체.

| 필드 | 타입 | 예 |
|---|---|---|
| Resource | string | `"gig"`, `"proposal"` |
| Table | string | `"gigs"`, `"proposals"` |
| Column | string | `"client_id"`, `"freelancer_id"` |

## 사용 예시

앱 부팅:

```go
if err := authz.Init("", []authz.OwnershipMapping{
    {Resource: "gig",      Table: "gigs",      Column: "client_id"},
    {Resource: "proposal", Table: "proposals", Column: "freelancer_id"},
}); err != nil {
    log.Fatal(err)
}
```

Go에서 직접 부르기(TANGO이 생성하는 호출과 같은 꼴):

```go
v, ev := authz.Check(ctx, toulmin.Backing{
    toulmin.InSpec{Name: "action", Value: "AcceptProposal"},
    toulmin.InSpec{Name: "resource", Value: "gig"},
    toulmin.InSpec{Name: "resource-id", Path: []string{"gig-id"}},
    toulmin.InSpec{Name: "claim", Path: []string{"current-user"}},
    toulmin.InSpec{Name: "owners", Path: []string{"owners"}},
})
if v < 0 {
    // 403, ev 는 실패 원인 error
}
```

대응하는 Rego 정책:

```rego
package authz

default allow := false

allow if {
    input.action == "AcceptProposal"
    input.resource == "gig"
    data.owners.gig[input.resource_id] == input.claims.user_id
}
```

## Owner lookup 쿼리 (원본 interface.yaml)

Rego `@ownership` 매핑마다 호출자가 `OwnerLookup<Resource>` 쿼리로 소유자를 조회해 `owners`에 채운다.

```sql
-- 직접 매핑 (@ownership workflow: workflows.org_id)
-- name: OwnerLookupWorkflow :one
SELECT org_id FROM workflows WHERE id = @id;

-- via join 매핑 (@ownership lesson: courses.instructor_id via lessons.course_id)
-- name: OwnerLookupLesson :one
SELECT c.instructor_id
FROM courses c
JOIN lessons l ON l.course_id = c.id
WHERE l.id = @id;
```

## 외부 의존성

- `github.com/open-policy-agent/opa/v1/rego` — 정책 평가
- `github.com/open-policy-agent/opa/v1/storage/inmem` — `data.owners` 인메모리 스토어
