//ff:func feature=auth type=util control=sequence
//ff:what newRecorderCtx — httptest recorder 에 묶인 최소 gin.Context 를 만든다
package auth

import (
	"net/http"
	"net/http/httptest"
	"testing"

	"github.com/gin-gonic/gin"
)

// newRecorderCtx builds a minimal gin.Context bound to an httptest recorder
// so cookie helpers can emit Set-Cookie headers we can inspect.
func newRecorderCtx(t *testing.T) (*gin.Context, *httptest.ResponseRecorder) {
	t.Helper()
	gin.SetMode(gin.TestMode)
	w := httptest.NewRecorder()
	c, _ := gin.CreateTestContext(w)
	c.Request = httptest.NewRequest(http.MethodGet, "/", nil)
	return c, w
}
