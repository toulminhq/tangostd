//ff:type feature=google type=model
//ff:what roundTripFunc — 시험용 http.RoundTripper: 요청을 네트워크 없이 함수로 답한다
package google

import "net/http"

type roundTripFunc func(*http.Request) (*http.Response, error)
