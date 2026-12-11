//ff:func feature=google type=util control=sequence
//ff:what roundTripFunc.RoundTrip — 함수를 불러 응답을 돌려준다
package google

import "net/http"

func (f roundTripFunc) RoundTrip(r *http.Request) (*http.Response, error) { return f(r) }
