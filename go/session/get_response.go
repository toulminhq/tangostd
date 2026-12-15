//ff:type feature=session type=model
//ff:what 세션 조회 응답 모델
package session

type GetResponse struct {
	Found bool
	Value string
}
