//ff:func feature=session type=util control=iteration dimension=1
//ff:what TestSet — stores key/value with ttl seconds; each missing input is an error; before Init it is an error
package session

import (
	"context"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSet(t *testing.T) {
	Init(NewMemorySession())
	ctx := toulmin.NewContext()
	key := toulmin.InSpec{Name: "key", Value: "k"}
	value := toulmin.InSpec{Name: "value", Value: "v"}
	ttl := toulmin.InSpec{Name: "ttl", Value: int64(60)}
	if err := Set(ctx, toulmin.Specs{key, value, ttl}); err != nil {
		t.Fatal(err)
	}
	var got string
	if _, _ = defaultModel.Get(context.Background(), "k", &got); got != "v" {
		t.Fatalf("stored %q", got)
	}
	for _, specs := range []toulmin.Specs{{value, ttl}, {key, ttl}, {key, value}} {
		if err := Set(ctx, specs); err == nil {
			t.Fatalf("expected error for %v", specs)
		}
	}
	Init(nil)
	if err := Set(ctx, toulmin.Specs{key, value, ttl}); err == nil {
		t.Fatal("before Init: want error")
	}
}
