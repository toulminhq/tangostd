//ff:func feature=policy type=engine control=sequence
//ff:what TestGuard_IPBlocked — tests Guard blocks request from blocked IP
package policy

import (
	"net/http/httptest"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestGuard_IPBlocked(t *testing.T) {
	blocklist := &IPListSpec{Purpose: "blocklist", List: []string{"1.2.3.4"}}

	g := toulmin.NewGraph("test:ip")
	auth := g.Rule(IsAuthenticated).With(toulmin.InSpec{Name: "user", Path: []string{"user"}})
	blocked := g.Counter(IsIPInList).With(blocklist).With(toulmin.InSpec{Name: "client-ip", Path: []string{"clientIP"}})
	blocked.Attacks(auth)

	handler := Guard(g, buildTestCtxFn(&testUser{ID: "u1"}, "1.2.3.4", nil))(okHandler)

	w := httptest.NewRecorder()
	req := httptest.NewRequest("GET", "/api", nil)
	handler.ServeHTTP(w, req)

	if w.Code != 403 {
		t.Errorf("expected 403 for blocked IP, got %d", w.Code)
	}
}
