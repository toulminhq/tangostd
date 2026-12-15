//go:build linux

//ff:func feature=file type=util control=sequence
//ff:what TestRecordsScale — opt-in bounded memory scan over 100 GB of generated TSV.
package file

import (
	"io"
	"os"
	"strings"
	"syscall"
	"testing"
	"time"
)

func TestRecordsScale(t *testing.T) {
	if os.Getenv("YONGOL_SCALE_TEST") != "100GB" {
		t.Skip("manual scale run")
	}

	const n = 100000000000

	row := strings.Repeat("a", 49997) + "\tb\n"
	start := time.Now()
	count := 0
	var first time.Duration
	err := readRecords(t.Context(), io.LimitReader(&repeatingTSV{row: row}, n), "tsv", false, 1, 0, func(any) error {
		if count == 0 {
			first = time.Since(start)
		}
		count++
		return nil
	})
	if err != nil || count != n/len(row) {
		t.Fatal(count, err)
	}
	var usage syscall.Rusage
	syscall.Getrusage(syscall.RUSAGE_SELF, &usage)
	t.Log("rows", count, "first", first, "elapsed", time.Since(start), "maxRSS KiB", usage.Maxrss)
}
