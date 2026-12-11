//ff:func feature=google type=util control=sequence
//ff:what checkClaims — claims 판정 그래프로 aud·iss·exp·만료·email_verified·sub/email 을 판정하고, 통과하면 신원을 만든다
package google

import (
	"errors"
	"strings"
	"time"
	"unicode/utf8"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// checkClaims validates tokeninfo claims against clientID (empty: reject
// everything, fail closed) with claimsGraph: aud equals clientID, iss is
// accounts.google.com with or without https://, exp (Unix seconds) is in
// the future, email_verified is exactly "true", sub is non-blank and email
// has a local part and a domain, both at most 255 bytes. A rejection is the
// first failing check in that order. It returns sub, the lower-cased email
// and display-name (name trimmed, or the email's local part, cut to 100
// runes).
func checkClaims(info map[string]any, clientID string) (map[string]any, error) {
	if clientID == "" {
		return nil, errors.New("google: client id is not configured")
	}
	ctx := toulmin.NewContext()
	ctx.Set("tokeninfo", info)
	ctx.Set("client-id", clientID)
	ctx.Set("now", time.Now().Unix())
	results, err := claimsGraph.Evaluate(ctx, toulmin.EvalOption{Trace: true})
	if err != nil {
		return nil, err
	}
	if results[0].Verdict <= 0 {
		return nil, firstRebuttal(results[0].Trace)
	}
	sub, email, at, _ := identityParts(claim(info, "sub"), claim(info, "email"))
	name := strings.TrimSpace(claim(info, "name"))
	if name == "" {
		name = email[:at]
	}
	if utf8.RuneCountInString(name) > 100 {
		name = string([]rune(name)[:100])
	}
	return map[string]any{"sub": sub, "email": email, "display-name": name}, nil
}
