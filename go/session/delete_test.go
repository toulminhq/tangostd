//ff:func feature=session type=util control=sequence
//ff:what TestDelete — removes the key from the model; a missing key input is an error; before Init it is an error
package session

import (
	"context"
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestDelete(t *testing.T) {
	m := NewMemorySession()
	Init(m)
	_ = m.Set(context.Background(), "k", "v", time.Minute)
	ctx := toulmin.NewContext()
	if err := Delete(ctx, toulmin.Backing{toulmin.InSpec{Name: "key", Value: "k"}}); err != nil {
		t.Fatal(err)
	}
	var got string
	if found, _ := m.Get(context.Background(), "k", &got); found {
		t.Fatalf("still stored: %q", got)
	}
	if err := Delete(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("expected missing key error")
	}
	Init(nil)
	if err := Delete(ctx, toulmin.Backing{toulmin.InSpec{Name: "key", Value: "k"}}); err == nil {
		t.Fatal("before Init: want error")
	}
}
