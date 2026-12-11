//ff:type feature=auth type=model
//ff:what sampleClaim — 시험용 claims 구조체 (JSON 태그로 claim 이름 지정)
package auth

// sampleClaim mirrors a project-local CurrentUser with JSON tags matching
// claim keys expected by the application.
type sampleClaim struct {
	UserID int64  `json:"user_id"`
	Email  string `json:"email"`
	Role   string `json:"role"`
	OrgID  int64  `json:"org_id"`
}
