//ff:func feature=feature type=rule control=sequence
//ff:what TestHasAttributeRule — attributes[key]==value via AttributeSpec (by type) or inputs key/value; input errors are -1 with evidence
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasAttributeRule(t *testing.T) {
	ctx := toulmin.NewContext()
	attrs := toulmin.InSpec{Name: "attributes", Value: map[string]any{"plan": "pro"}}
	key := func(v any) toulmin.InSpec { return toulmin.InSpec{Name: "key", Value: v} }
	value := toulmin.InSpec{Name: "value", Value: "pro"}
	if v, ev := HasAttribute(ctx, toulmin.Backing{attrs, &AttributeSpec{Key: "plan", Value: "pro"}}); v != 1 || ev != nil {
		t.Fatalf("spec match: %v, %v", v, ev)
	}
	if v, ev := HasAttribute(ctx, toulmin.Backing{&AttributeSpec{Key: "plan", Value: "free"}, attrs}); v != -1 || ev != nil {
		t.Fatalf("spec mismatch: %v, %v", v, ev)
	}
	if v, ev := HasAttribute(ctx, toulmin.Backing{attrs, key("plan"), value}); v != 1 || ev != nil {
		t.Fatalf("input match: %v, %v", v, ev)
	}
	if v, ev := HasAttribute(ctx, toulmin.Backing{attrs, key("tier"), value}); v != -1 || ev != nil {
		t.Fatalf("missing key: %v, %v", v, ev)
	}
	if v, ev := HasAttribute(ctx, toulmin.Backing{attrs, value}); v != -1 || ev == nil {
		t.Fatalf("no key: %v, %v", v, ev)
	}
	if v, ev := HasAttribute(ctx, toulmin.Backing{attrs, key("plan")}); v != -1 || ev == nil {
		t.Fatalf("no value: %v, %v", v, ev)
	}
	notMap := toulmin.InSpec{Name: "attributes", Value: "not-a-map"}
	if v, ev := HasAttribute(ctx, toulmin.Backing{notMap, &AttributeSpec{Key: "plan", Value: "pro"}}); v != -1 || ev == nil {
		t.Fatalf("non-map attributes: %v, %v", v, ev)
	}
}
