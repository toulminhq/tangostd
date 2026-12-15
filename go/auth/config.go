//ff:type feature=auth type=model
//ff:what Config — JWT 발급/검증과 쿠키 발급에 필요한 설정
package auth

import "time"

// Config captures runtime JWT settings. Only the env variable NAME is stored;
// the actual secret value is read from os.Getenv on every Issue/Refresh/Verify
// call. This preserves the ability to rotate secrets without re-calling
// Configure and keeps test isolation simple via t.Setenv.
type Config struct {
	// SessionTTL caps tokens at the session's original deadline across rotations.
	SessionTTL time.Duration
	Issuer     string
	Audience   string

	// SecretEnv is the name of the environment variable holding the signing
	// secret (e.g. "JWT_SECRET"). Empty SecretEnv causes issue/verify calls
	// to return an error.
	SecretEnv string
	// AccessTTL is the lifetime of access tokens issued via IssueToken.
	AccessTTL time.Duration
	// RefreshTTL is the lifetime of refresh tokens issued via RefreshToken.
	RefreshTTL time.Duration

	// Mode selects the session-token transport:
	//   - "cookie": HttpOnly cookies + CSRF middleware.
	//   - "bearer": Authorization header only (mobile / API-only clients).
	//   - "hybrid": Authorization header preferred, cookie fallback.
	// An empty string is treated as bearer — SetAuthCookies /
	// ClearAuthCookies no-op.
	Mode string
	// CookieAttrs carries the Set-Cookie parameters used by SetAuthCookies
	// and ClearAuthCookies. Ignored when Mode == "bearer".
	CookieAttrs CookieAttrs
}
