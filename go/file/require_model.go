//ff:func feature=file type=util control=sequence
//ff:what requireModel — returns the package model set by Init, or an error if Init was not called
package file

import "errors"

// requireModel returns the package model set by Init. Before Init (or after
// Init(nil)) it returns an error so the do functions fail instead of panicking.
func requireModel() (FileModel, error) {
	if defaultModel == nil {
		return nil, errors.New("file: model not configured (call file.Init first)")
	}
	return defaultModel, nil
}
