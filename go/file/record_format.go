//ff:func feature=file type=util control=selection
//ff:what recordFormat — check supported record encodings
package file

import "fmt"

func recordFormat(format string) error {
	switch format {
	case "tsv", "csv", "jsonl", "text":
	default:
		return fmt.Errorf("file: unsupported format %q", format)
	}
	return nil
}
