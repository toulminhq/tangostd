//ff:func feature=google type=util control=sequence
//ff:what getTokeninfo — GET <base>/tokeninfo?id_token=… 를 보내 200 이 아니면 오류, https·루프백 http 가 아닌 주소는 거절, 본문은 tokeninfo 로 읽는다
package google

import (
	"context"
	"encoding/json"
	"fmt"
	"io"
	"net/http"
)

// getTokeninfo asks Google (base) to verify token's signature and expiry.
// token must already be JWT-shaped (isJWTShape), so it is put in the query
// as is. base must be https, or http on a loopback host
// (allowedTokeninfoURL). A transport error, a status other than 200, or a
// body that does not decode within maxBodyLen bytes is an error.
func getTokeninfo(ctx context.Context, base, token string) (tokeninfo, error) {
	var info tokeninfo
	req, err := http.NewRequestWithContext(ctx, http.MethodGet, base+"/tokeninfo?id_token="+token, nil)
	if err != nil {
		return info, err
	}
	if !allowedTokeninfoURL(req.URL) {
		return info, fmt.Errorf("google tokeninfo: base %q is neither https nor a loopback http address", base)
	}
	resp, err := currentClient().Do(req)
	if err != nil {
		return info, err
	}
	defer resp.Body.Close()
	if resp.StatusCode != http.StatusOK {
		return info, fmt.Errorf("google tokeninfo: status %d", resp.StatusCode)
	}
	if err := json.NewDecoder(io.LimitReader(resp.Body, maxBodyLen)).Decode(&info); err != nil {
		return info, fmt.Errorf("google tokeninfo: decode: %w", err)
	}
	return info, nil
}
