//ff:func feature=cache type=util control=sequence
//ff:what requireModel — returns the package model set by Init, or an error if Init was not called
package cache

import "errors"

// requireModel returns the package model set by Init. Before Init (or after
// Init(nil)) it returns an error so the do functions fail instead of panicking.
func requireModel() (CacheModel, error) {
	if defaultModel == nil {
		return nil, errors.New("cache: model not configured (call cache.Init first)")
	}
	return defaultModel, nil
}
