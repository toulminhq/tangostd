//ff:func feature=feature type=util control=iteration dimension=1
//ff:what specOf — finds the first Spec of type T in specs by type, not by position
package feature

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// specOf returns the first element of specs whose dynamic type is T, so a
// typed criterion Spec (e.g. *RegionSpec) is found wherever it sits among
// InSpecs. ok is false when specs holds none.
func specOf[T toulmin.Spec](specs toulmin.Specs) (T, bool) {
	for _, sp := range specs {
		if t, ok := sp.(T); ok {
			return t, true
		}
	}
	var zero T
	return zero, false
}
