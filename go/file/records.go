//ff:func feature=file type=engine control=sequence
//ff:what Records — bind a lazy, single-use stream of data records.
package file

import (
	"context"
	"errors"
	"fmt"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"sync"
	"sync/atomic"
)

func Records(ctx toulmin.Context, b toulmin.Backing) error {
	key, err := toulmin.Arg[string](ctx, b, "key")
	if err != nil {
		return err
	}
	format, err := toulmin.Arg[string](ctx, b, "format")
	if err != nil {
		return err
	}
	if err := recordFormat(format); err != nil {
		return err
	}
	header, err := toulmin.OptArg[bool](ctx, b, "header")
	if err != nil {
		return err
	}
	if header && format != "csv" && format != "tsv" {
		return fmt.Errorf("file: header requires csv or tsv")
	}
	start, err := recordBound(ctx, b, "start", 1)
	if err != nil {
		return err
	}
	end, err := recordBound(ctx, b, "end", 0)
	if err != nil {
		return err
	}
	if end != 0 && end < start {
		return fmt.Errorf("file: reversed record range")
	}
	model, err := requireModel()
	if err != nil {
		return err
	}
	var used atomic.Bool
	stream := func(parent context.Context, yield func(any) error) (failure error) {
		if !used.CompareAndSwap(false, true) {
			return fmt.Errorf("file: records already consumed")
		}
		if err := parent.Err(); err != nil {
			return err
		}
		src, err := model.Download(parent, key)
		if err != nil {
			return wrapNotFound(err)
		}
		closeSource := sync.OnceValue(src.Close)
		stop := context.AfterFunc(parent, func() { closeSource() })
		defer func() {
			stop()
			closeErr := closeSource()
			if cancelErr := parent.Err(); cancelErr != nil && !errors.Is(failure, cancelErr) {
				failure = errors.Join(cancelErr, failure)
			}
			if closeErr != nil {
				failure = errors.Join(failure, closeErr)
			}
		}()
		return readRecords(parent, src, format, header, start, end, yield)
	}
	return b.Set(ctx, "result", stream)
}
