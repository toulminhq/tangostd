//ff:type feature=mfa type=model
//ff:what now — CheckTotp 가 읽는 현재 시각 (시험에서 바꾼다)
package mfa

import "time"

// now is the clock CheckTotp reads; tests replace it.
var now = time.Now
