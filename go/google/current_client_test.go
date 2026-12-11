//ff:func feature=google type=util control=sequence
//ff:what TestCurrentClient — Init(nil) 은 http.DefaultClient, 넣은 클라이언트는 그대로
package google

import (
	"net/http"
	"testing"
)

func TestCurrentClient(t *testing.T) {
	Init(nil)
	if currentClient() != http.DefaultClient {
		t.Fatal("nil must mean http.DefaultClient")
	}
	c := &http.Client{}
	Init(c)
	defer Init(nil)
	if currentClient() != c {
		t.Fatal("injected client not used")
	}
}
