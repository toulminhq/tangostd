//ff:type feature=crypto type=model
//ff:what Funcs — the crypto package's TANGO-callable functions (Encrypt, Decrypt, GenerateOTP, VerifyOTP, HashToken)
package crypto

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"Encrypt": {Fn: Encrypt, Usage: `
in:
  plaintext: string
  key: string
out:
  ciphertext: string
`},
	"Decrypt": {Fn: Decrypt, Usage: `
in:
  ciphertext: string
  key: string
out:
  plaintext: string
`},
	"GenerateOTP": {Fn: GenerateOTP, Usage: `
in:
  issuer: string
  account-name: string
out:
  secret: string
  url: string
`},
	"VerifyOTP": {Fn: VerifyOTP, Usage: `
in:
  code: string
  secret: string
`},
	"HashToken": {Fn: HashToken, Usage: `
in:
  token: string
out:
  hash: string
`},
}
