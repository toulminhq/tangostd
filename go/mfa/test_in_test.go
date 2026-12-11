//ff:func feature=mfa type=util control=sequence
//ff:what in — 시험 도우미: 값 입력 InSpec
package mfa

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func in(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
