//ff:func feature=mfa type=util control=sequence
//ff:what keySpecs — 시험 도우미: key-env·domain 입력 뒤에 나머지 backing 를 붙인다
package mfa

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func keySpecs(rest ...toulmin.Spec) toulmin.Backing {
	return append(toulmin.Backing{in("key-env", testKeyEnv), in("domain", "nisabit")}, rest...)
}
