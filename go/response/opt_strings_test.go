//ff:func feature=response type=util control=sequence
//ff:what TestOptStrings — 있는 값·없는 값(""), 타입 오류
package response

import (
	"reflect"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestOptStrings(t *testing.T) {
	ctx := toulmin.NewContext()
	got, err := optStrings(ctx, toulmin.Backing{toulmin.InSpec{Name: "a", Value: "x"}}, "a", "b")
	if err != nil || !reflect.DeepEqual(got, map[string]string{"a": "x", "b": ""}) {
		t.Fatalf("got %v %v", got, err)
	}
	if _, err := optStrings(ctx, toulmin.Backing{toulmin.InSpec{Name: "a", Value: 1}}, "a"); err == nil {
		t.Fatal("want type error")
	}
}
