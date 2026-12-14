//ff:func feature=moderate type=util control=sequence
//ff:what classify — scores the input body for a category with the ClassifierSpec or the input classifier
package moderate

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// classify returns the classifier's score of the input body for category.
// The classifier is the *ClassifierSpec anywhere in backing (TANGO 기준 clause
// or Go .With); without one it is the input classifier. A missing or
// mistyped input, or a nil classifier, is an error.
func classify(ctx toulmin.Context, backing toulmin.Backing, category string) (float64, error) {
	body, err := toulmin.Arg[string](ctx, backing, "body")
	if err != nil {
		return 0, err
	}
	var c Classifier
	if cs, ok := specOf[*ClassifierSpec](backing); ok {
		c = cs.Classifier
	} else if c, err = toulmin.Arg[Classifier](ctx, backing, "classifier"); err != nil {
		return 0, err
	}
	if c == nil {
		return 0, fmt.Errorf("moderate: classifier is nil")
	}
	return c.Predict(body, category), nil
}
