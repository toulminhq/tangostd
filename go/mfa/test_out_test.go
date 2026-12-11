//ff:func feature=mfa type=util control=sequence
//ff:what out — 시험 도우미: 이름과 같은 맥락 키로 쓰는 OutSpec
package mfa

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func out(name string) toulmin.OutSpec { return toulmin.OutSpec{Name: name, Path: []string{name}} }
