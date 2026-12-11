//ff:func feature=cache type=util control=selection
//ff:what 메모리 캐시 Get — 키 존재 여부와 만료 시각 확인 후 저장된 JSON을 dst로 디코딩
package cache

import (
	"context"
	"encoding/json"
	"time"
)

// Get decodes the live value of key into dst. An absent or expired key is
// found = false with no error; a value that does not decode into dst is
// found = true with the JSON error.
func (c *memoryCache) Get(_ context.Context, key string, dst any) (bool, error) {
	c.mu.RLock()
	entry, ok := c.store[key]
	c.mu.RUnlock()
	if !ok || time.Now().After(entry.expiresAt) {
		return false, nil
	}
	return true, json.Unmarshal([]byte(entry.value), dst)
}
