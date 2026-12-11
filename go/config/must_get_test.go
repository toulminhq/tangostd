//ff:func feature=config type=util control=sequence
//ff:what TestMustGetEnv — MustGet returns a set variable and panics on an empty one
package config

import "testing"

func TestMustGetEnv(t *testing.T) {
	t.Setenv("TEST_CONFIG_MUST_ENV", "value")
	if v := MustGet("TEST_CONFIG_MUST_ENV"); v != "value" {
		t.Fatalf("got %q", v)
	}
	t.Setenv("TEST_CONFIG_MUST_ENV", "")
	defer func() {
		if recover() == nil {
			t.Fatal("expected panic")
		}
	}()
	MustGet("TEST_CONFIG_MUST_ENV")
}
