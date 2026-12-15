//ff:func feature=file type=util control=selection
//ff:what recordValue — decode one record without assigning business meaning.
package file

import (
	"bytes"
	"encoding/json"
	"fmt"
	"io"
)

func recordValue(data []byte, format string, names []string) (any, error) {
	switch format {
	case "text":
		return string(data), nil
	case "jsonl":
		var value any
		d := json.NewDecoder(bytes.NewReader(data))
		d.UseNumber()
		if err := d.Decode(&value); err != nil {
			return nil, err
		}
		if d.Decode(new(any)) != io.EOF {
			return nil, fmt.Errorf("trailing JSON data")
		}
		return value, nil
	}
	return recordColumns(data, format, names)
}
