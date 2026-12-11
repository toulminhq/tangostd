//ff:func feature=authz type=util control=sequence
//ff:what TestInit — DISABLE_AUTHZ 우회, 경로 필수, OPA_POLICY_PATH 폴백, 읽기 실패, 정책 로딩
package authz

import (
	"os"
	"path/filepath"
	"testing"
)

func TestInit(t *testing.T) {
	defer func() { globalPolicy = ""; globalOwnerships = nil }()
	maps := []OwnershipMapping{{Resource: "gig", Table: "gigs", Column: "client_id"}}

	t.Setenv("DISABLE_AUTHZ", "1")
	if err := Init("", maps); err != nil {
		t.Fatalf("disabled: %v", err)
	}
	if len(globalOwnerships) != 1 || globalPolicy != "" {
		t.Fatalf("disabled state: %v %q", globalOwnerships, globalPolicy)
	}
	t.Setenv("DISABLE_AUTHZ", "")

	t.Setenv("OPA_POLICY_PATH", "")
	if err := Init("", nil); err == nil {
		t.Fatal("expected error when no policy path")
	}

	dir := t.TempDir()
	if err := Init(filepath.Join(dir, "missing.rego"), nil); err == nil {
		t.Fatal("expected read error")
	}

	policy := filepath.Join(dir, "policy.rego")
	if err := os.WriteFile(policy, []byte("package authz\n"), 0o600); err != nil {
		t.Fatal(err)
	}
	t.Setenv("OPA_POLICY_PATH", policy)
	if err := Init("", maps); err != nil || globalPolicy != "package authz\n" {
		t.Fatalf("env path: %v %q", err, globalPolicy)
	}
}
