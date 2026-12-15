//ff:func feature=file type=util control=iteration dimension=1
//ff:what recordColumns — assign column names when requested
package file

import "fmt"

func recordColumns(data []byte, format string, names []string) (any, error) {
	fields, err := recordFields(data, format)
	if err != nil || names == nil {
		return fields, err
	}
	if len(fields) != len(names) {
		return nil, fmt.Errorf("got %d fields, expected %d", len(fields), len(names))
	}
	m := make(map[string]any, len(names))
	for i, k := range names {
		m[k] = fields[i]
	}
	return m, nil
}
