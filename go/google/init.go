//ff:func feature=google type=util control=sequence
//ff:what Init — FetchTokeninfo 가 쓰는 패키지 기본 *http.Client 를 주입한다 (nil 이면 http.DefaultClient)
package google

import (
	"net/http"
	"sync"
)

var (
	clientMu   sync.RWMutex
	httpClient *http.Client
)

// Init sets the *http.Client FetchTokeninfo sends requests with. nil (the
// default) means http.DefaultClient. Tests inject a client whose transport
// answers in process, so no network is used.
func Init(c *http.Client) {
	clientMu.Lock()
	httpClient = c
	clientMu.Unlock()
}
