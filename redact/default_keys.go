//ff:type feature=redact type=model
//ff:what DefaultKeys — 자주 쓰이는 민감 필드 키 집합
package redact

// DefaultKeys is the baseline map of sensitive attribute keys used by
// ReplaceAttr. Generated logger init copies this map and extends it with
// DDL `-- @sensitive` column names.
//
// Keys are all lowercase; ReplaceAttr lowercases the incoming attr.Key
// before lookup. Each key is listed in snake_case and, where TANGO names it
// that way, kebab-case (refresh-token, password-hash, secret-enc).
var DefaultKeys = map[string]bool{
	"password":      true,
	"password_hash": true,
	"passwordhash":  true,
	"secret":        true,
	"token":         true,
	"access_token":  true,
	"refresh_token": true,
	"api_key":       true,
	"apikey":        true,
	"ssn":           true,
	"credit_card":   true,
	"cvv":           true,
	"authorization": true,
	// TANGO input and output names are kebab-case.
	"password-hash": true,
	"access-token":  true,
	"refresh-token": true,
	"api-key":       true,
	"credit-card":   true,
	"id_token":      true,
	"id-token":      true,
	"client_secret": true,
	"client-secret": true,
	"private_key":   true,
	"private-key":   true,
	"secret_enc":    true,
	"secret-enc":    true,
	"cookie":        true,
	"set-cookie":    true,
}
