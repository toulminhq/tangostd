//ff:type feature=google type=model
//ff:what google 상수 — tokeninfo 기본 주소, ID 토큰 최대 길이, 응답 본문 최대 길이, 요청 제한 시간
package google

import "time"

// defaultBaseURL is Google's tokeninfo host; maxTokenLen bounds the ID token
// accepted before any request; maxBodyLen bounds the tokeninfo answer read;
// requestTimeout bounds one tokeninfo call.
const (
	defaultBaseURL = "https://oauth2.googleapis.com"
	maxTokenLen    = 4096
	maxBodyLen     = 1 << 20
	requestTimeout = 5 * time.Second
)
