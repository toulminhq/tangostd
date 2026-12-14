//ff:func feature=authz type=util control=sequence
//ff:what TestCheck — 허용 +1, 거부·미초기화·입력 오류·OPA 실패 -1(근거 error), DISABLE_AUTHZ 우회, claim·owners 전달
package authz

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestCheck(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	base := toulmin.Backing{in("action", "TestOp"), in("resource", "test")}
	type claim struct {
		UserID int64  `json:"user_id"`
		Email  string `json:"email"`
		Role   string `json:"role"`
		OrgID  int64  `json:"org_id"`
	}
	good := claim{UserID: 1, Email: "x@y.z", Role: "admin", OrgID: 42}
	defer func() { globalPolicy = "" }()

	// DISABLE_AUTHZ=1 bypasses even an uninitialized policy.
	t.Setenv("DISABLE_AUTHZ", "1")
	globalPolicy = ""
	if v, ev := Check(ctx, toulmin.Backing{}); v != 1 || ev != nil {
		t.Fatalf("disabled: %v %v", v, ev)
	}
	t.Setenv("DISABLE_AUTHZ", "")

	// Not initialized.
	if v, ev := Check(ctx, base); v != -1 || ev.(error).Error() != "authz not initialized" {
		t.Fatalf("not initialized: %v %v", v, ev)
	}

	// Claim passthrough: struct, pointer, nil.
	globalPolicy = "package authz\n\ndefault allow := false\n\nallow if {\n\tinput.action == \"TestOp\"\n\tinput.claims.user_id == 1\n\tinput.claims.org_id == 42\n\tinput.claims.role == \"admin\"\n}\n"
	if v, ev := Check(ctx, append(base, in("claim", good))); v != 1 || ev != nil {
		t.Fatalf("struct claim: %v %v", v, ev)
	}
	if v, ev := Check(ctx, append(base, in("claim", &good))); v != 1 || ev != nil {
		t.Fatalf("pointer claim: %v %v", v, ev)
	}
	if v, ev := Check(ctx, base); v != -1 || ev.(error).Error() != "forbidden" {
		t.Fatalf("nil claim: %v %v", v, ev)
	}

	// Input errors.
	if v, ev := Check(ctx, toulmin.Backing{}); v != -1 || ev == nil {
		t.Fatalf("missing action: %v %v", v, ev)
	}
	if v, ev := Check(ctx, toulmin.Backing{in("action", "a")}); v != -1 || ev == nil {
		t.Fatalf("missing resource: %v %v", v, ev)
	}
	if v, ev := Check(ctx, append(base, in("resource-id", int64(9)))); v != -1 || ev == nil {
		t.Fatalf("bad resource-id: %v %v", v, ev)
	}
	if v, ev := Check(ctx, append(base, in("owners", map[string]any{}))); v != -1 || ev == nil {
		t.Fatalf("bad owners: %v %v", v, ev)
	}

	// Owners reach data.owners; resource-id reaches input.resource_id.
	globalPolicy = "package authz\n\ndefault allow := false\n\nallow if {\n\tdata.owners.gig[input.resource_id] == input.claims.user_id\n}\n"
	owned := toulmin.Backing{in("action", "AcceptProposal"), in("resource", "gig"), in("resource-id", "99"),
		in("claim", map[string]any{"user_id": int64(42)}),
		in("owners", map[string]map[string]any{"gig": {"99": int64(42)}})}
	if v, ev := Check(ctx, owned); v != 1 || ev != nil {
		t.Fatalf("owner allow: %v %v", v, ev)
	}

	// OPA eval failure (policy does not compile).
	globalPolicy = "package authz\n\nallow if {"
	if v, ev := Check(ctx, base); v != -1 || ev == nil {
		t.Fatalf("eval failure: %v %v", v, ev)
	}

	// Undefined allow → empty result set → forbidden.
	globalPolicy = "package authz\n\nallow if {\n\tinput.action == \"other\"\n}\n"
	if v, ev := Check(ctx, base); v != -1 || ev.(error).Error() != "forbidden" {
		t.Fatalf("undefined: %v %v", v, ev)
	}

	// Non-bool allow → forbidden.
	globalPolicy = "package authz\n\nallow := \"yes\"\n"
	if v, ev := Check(ctx, base); v != -1 || ev.(error).Error() != "forbidden" {
		t.Fatalf("non-bool: %v %v", v, ev)
	}
}
