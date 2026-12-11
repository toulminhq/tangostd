//ff:func feature=config type=util control=sequence
//ff:what TestGetEnv — Get returns a set variable and "" for an unset one
package config

import "testing"

func TestGetEnv(t *testing.T) {
	t.Setenv("TEST_CONFIG_GET_ENV", "hello")
	if v := Get("TEST_CONFIG_GET_ENV"); v != "hello" {
		t.Fatalf("set: got %q", v)
	}
	if v := Get("TEST_CONFIG_GET_ENV_UNSET"); v != "" {
		t.Fatalf("unset: got %q", v)
	}
}
