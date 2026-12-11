//ff:type feature=google type=model
//ff:what tokeninfo — Google tokeninfo 응답의 클레임(모두 문자열)
package google

// tokeninfo is the JSON body Google's tokeninfo endpoint returns; every claim
// is a string there (email_verified is "true"/"false", exp is Unix seconds).
type tokeninfo struct {
	Iss           string `json:"iss"`
	Aud           string `json:"aud"`
	Sub           string `json:"sub"`
	Email         string `json:"email"`
	EmailVerified string `json:"email_verified"`
	Exp           string `json:"exp"`
	Name          string `json:"name"`
}
