//ff:func feature=file type=util control=sequence
//ff:what recordFields — split plain TSV or parse one CSV logical record.
package file

import (
	"bytes"
	"encoding/csv"
	"fmt"
	"io"
	"strings"
)

func recordFields(data []byte, format string) ([]string, error) {
	if format == "tsv" {
		return strings.Split(string(data), "\t"), nil
	}
	r := csv.NewReader(bytes.NewReader(data))
	fields, err := r.Read()
	if err != nil {
		return nil, err
	}
	if _, err = r.Read(); err != io.EOF {
		return nil, fmt.Errorf("invalid CSV boundary")
	}
	return fields, nil
}
