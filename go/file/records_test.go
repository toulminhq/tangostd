//ff:func feature=file type=util control=sequence
//ff:what TestRecords — lazy open, single consumption, failures and cancellation
package file

import (
	"context"
	"errors"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"io"
	"strings"
	"testing"
	"time"
)

func TestRecords(t *testing.T) {
	defer Init(defaultModel)
	model := &recordsModel{Reader: strings.NewReader("hello\n")}
	Init(model)
	ctx := toulmin.NewContext()
	b := toulmin.Backing{toulmin.InSpec{Name: "key", Value: "file"}, toulmin.InSpec{Name: "format", Value: "text"}, toulmin.OutSpec{Name: "result", Path: []string{"rows"}}}
	if err := Records(ctx, append(b, toulmin.InSpec{Name: "end", Path: []string{"missing"}})); err == nil {
		t.Fatal("unresolved range")
	}
	bind := func() func(context.Context, func(any) error) error {
		if err := Records(ctx, b); err != nil {
			t.Fatal(err)
		}
		raw, _ := ctx.Get("rows")
		return raw.(func(context.Context, func(any) error) error)
	}
	stream := bind()
	if model.opened != 0 {
		t.Fatal("opened before use")
	}
	accept := func(any) error { return nil }
	if err := stream(t.Context(), accept); err != nil || model.closed != 1 {
		t.Fatal(err, model.closed)
	}
	if err := stream(t.Context(), accept); err == nil || model.opened != 1 {
		t.Fatal(err)
	}
	stop := errors.New("body")
	model.Reader = strings.NewReader("a\nb\n")
	model.closeErr = errors.New("close")
	err := bind()(t.Context(), func(any) error { return stop })
	if !errors.Is(err, stop) || !errors.Is(err, model.closeErr) || model.closed != 2 {
		t.Fatal(err)
	}
	reader, writer := io.Pipe()
	defer writer.Close()
	model.Reader = reader
	writer.CloseWithError(io.ErrUnexpectedEOF)
	if err := bind()(t.Context(), accept); !errors.Is(err, io.ErrUnexpectedEOF) || model.closed != 3 {
		t.Fatal(err)
	}
	reader, writer = io.Pipe()
	defer writer.Close()
	model.Reader = reader
	parent, cancel := context.WithCancel(t.Context())
	defer cancel()
	go func() { writer.Write([]byte("incomplete")); cancel() }()
	done := make(chan error, 1)
	stream = bind()
	go func() { done <- stream(parent, accept) }()
	select {
	case err := <-done:
		if !errors.Is(err, context.Canceled) || model.closed != 4 {
			t.Fatal(err, model.closed)
		}
	case <-time.After(2 * time.Second):
		t.Fatal("blocked read on cancellation")
	}
}
