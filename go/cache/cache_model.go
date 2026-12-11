//ff:type feature=cache type=model
//ff:what 캐시 모델 인터페이스 — TTL 기반 키-값 저장소 계약 (Set은 JSON 인코딩, Get은 JSON 디코딩 + 있음 여부)
package cache

import (
	"context"
	"time"
)

// CacheModel provides key-value + TTL storage for data efficiency (caching).
//
// Set JSON-encodes value; Get JSON-decodes the stored value into dst (a
// pointer), so a value comes back as it went in. Get reports found = false,
// with no error and dst untouched, when the key is absent or expired.
type CacheModel interface {
	Set(ctx context.Context, key string, value any, ttl time.Duration) error
	Get(ctx context.Context, key string, dst any) (found bool, err error)
	Delete(ctx context.Context, key string) error
}
