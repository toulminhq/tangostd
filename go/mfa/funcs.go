//ff:type feature=mfa type=model
//ff:what Funcs — the mfa package's TANGO-callable functions (NewTotpSecret, CheckTotp, GenerateBackupCodes, HashBackupCode)
package mfa

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"NewTotpSecret": {Fn: NewTotpSecret, Usage: `
in:
  user-id: int64
  account-name: string
  issuer: string
  key-env: string
  domain: string
out:
  secret: string
  secret-enc: string
  otpauth-uri: string
`},
	"CheckTotp": {Fn: CheckTotp, Usage: `
in:
  user-id: int64
  secret-enc: string
  code: string
  last-used-step: int64
  key-env: string
  domain: string
out:
  failed: bool
  step: int64
`},
	"GenerateBackupCodes": {Fn: GenerateBackupCodes, Usage: `
in:
  user-id: int64
  key-env: string
  domain: string
out:
  codes: "[]string"
  hashes: "[]string"
`},
	"HashBackupCode": {Fn: HashBackupCode, Usage: `
in:
  user-id: int64
  code: string
  key-env: string
  domain: string
out:
  hash: string
`},
}
