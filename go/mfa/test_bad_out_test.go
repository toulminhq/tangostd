//ff:func feature=mfa type=util control=sequence
//ff:what badOut — 시험 도우미: 경로가 없어 Backing.Set 이 실패하는 OutSpec
package mfa

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func badOut(name string) toulmin.OutSpec { return toulmin.OutSpec{Name: name} }
