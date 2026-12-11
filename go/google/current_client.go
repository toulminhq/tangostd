//ff:func feature=google type=util control=sequence
//ff:what currentClient — Init 으로 넣은 *http.Client, 없으면 http.DefaultClient
package google

import "net/http"

// currentClient returns the injected client under a read lock, or
// http.DefaultClient.
func currentClient() *http.Client {
	clientMu.RLock()
	defer clientMu.RUnlock()
	if httpClient == nil {
		return http.DefaultClient
	}
	return httpClient
}
