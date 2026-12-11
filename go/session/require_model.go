//ff:func feature=session type=util control=sequence
//ff:what requireModel — returns the package model set by Init, or an error if Init was not called
package session

import "errors"

// requireModel returns the package model set by Init. Before Init (or after
// Init(nil)) it returns an error so the do functions fail instead of panicking.
func requireModel() (SessionModel, error) {
	if defaultModel == nil {
		return nil, errors.New("session: model not configured (call session.Init first)")
	}
	return defaultModel, nil
}
