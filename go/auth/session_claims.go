//ff:func feature=auth type=util control=sequence
//ff:what sessionClaims — bind both issued tokens to the original PostgreSQL session creation time.
package auth

import (
	"fmt"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"time"
)

func sessionClaims(ctx toulmin.Context, b toulmin.Backing, cfg Config, claims any) (any, error) {
	raw, provided := b.Get(ctx, "session-start")
	if !provided {
		return claims, nil
	}
	if cfg.SessionTTL <= 0 {
		return nil, fmt.Errorf("auth: session TTL not configured")
	}
	started, err := time.Parse(time.RFC3339Nano, fmt.Sprint(raw))
	if err != nil {
		return nil, fmt.Errorf("auth: invalid session start: %w", err)
	}
	m, err := claimsToMap(claims)
	if err != nil {
		return nil, err
	}
	m["session_until"] = started.Add(cfg.SessionTTL).Unix()
	return m, nil
}
