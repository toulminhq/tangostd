//ff:func feature=response type=util control=sequence
//ff:what TestFile — 내용으로 KindFile 응답, 입력 오류는 그대로 오류
package response

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFile(t *testing.T) {
	ctx := toulmin.NewContext()
	backing := toulmin.Backing{toulmin.InSpec{Name: "content", Value: "hi"}, toulmin.InSpec{Name: "filename", Value: "a.txt"}}
	if err := File(ctx, backing); err != nil {
		t.Fatal(err)
	}
	got, _ := From(ctx)
	if got.Kind != KindFile || got.Status != 0 || string(got.File.Content) != "hi" || got.File.Disposition != "attachment" {
		t.Fatalf("got %#v", got)
	}
	if err := File(ctx, nil); err == nil {
		t.Fatal("want error")
	}
}
