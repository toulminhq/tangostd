//ff:func feature=diagnostic type=generator control=iteration dimension=1
//ff:what GenerateCodes — codes.yaml의 살아 있는 코드를 Go 상수 파일(codes_gen.go) 내용으로 만든다(gofmt)
package diagnostic

import (
	"bytes"
	"fmt"
	"go/format"
)

// GenerateCodes returns the source of codes_gen.go for package pkg: one
// constant per live code (retired codes get none), named by Name and
// commented with Summary, in the order of infos. infos should come from
// ParseCodes. When the result does not format (a bad name), the raw text
// is returned so the compiler reports it.
func GenerateCodes(pkg string, infos []CodeInfo) []byte {
	var b bytes.Buffer
	fmt.Fprintf(&b, "// Code generated from codes.yaml by diagnostic.GenerateCodes. DO NOT EDIT.\n\npackage %s\n\n", pkg)
	b.WriteString("// Diagnostic codes, generated from codes.yaml: the single source of each\n")
	b.WriteString("// code's summary, legacy names, explanation and examples (yongl <ssot> codes,\n")
	b.WriteString("// yongl explain <code>). The level follows the kind letter (CodeLevel).\n")
	b.WriteString("const (\n")
	for _, c := range infos {
		if c.Retired {
			continue
		}
		fmt.Fprintf(&b, "\t%s = %q // %s\n", c.Name, c.Code, c.Summary)
	}
	b.WriteString(")\n")
	src, err := format.Source(b.Bytes())
	if err != nil {
		return b.Bytes()
	}
	return src
}
