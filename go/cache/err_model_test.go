//ff:type feature=cache type=model
//ff:what errModel — test CacheModel whose Get fails (other methods unused)
package cache

// errModel embeds a nil CacheModel and overrides Get to fail; tests use it
// for the model-failure branch of the Get do.
type errModel struct {
	CacheModel
}
