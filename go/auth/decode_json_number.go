//ff:func feature=auth type=util control=sequence
//ff:what decodeJSONNumber — JSON 을 숫자는 json.Number 로 보존해 디코드한다 (2^53 넘는 정수 정밀도 유지)
package auth

import (
	"bytes"
	"encoding/json"
)

// decodeJSONNumber decodes raw into v keeping every number as json.Number,
// so integers beyond 2^53 (e.g. 9007199254740993) survive a round trip that
// a float64 decode would round.
func decodeJSONNumber(raw []byte, v any) error {
	dec := json.NewDecoder(bytes.NewReader(raw))
	dec.UseNumber()
	return dec.Decode(v)
}
