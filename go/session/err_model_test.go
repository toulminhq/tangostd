//ff:type feature=session type=model
//ff:what errModel — test SessionModel whose Get fails (other methods unused)
package session

// errModel embeds a nil SessionModel and overrides Get to fail; tests use it
// for the model-failure branch of the Get do.
type errModel struct {
	SessionModel
}
