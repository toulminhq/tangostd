//ff:func feature=authz type=util control=sequence
//ff:what TestCheck — 허용 +1, 거부·미초기화·입력 오류·판정 실패 -1(근거 error), DISABLE_AUTHZ 우회, claim·owners 전달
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
	defer func() { globalPolicy = nil }()

	// DISABLE_AUTHZ=1 bypasses even an uninitialized policy.
	t.Setenv("DISABLE_AUTHZ", "1")
	globalPolicy = nil
	if v, ev := Check(ctx, toulmin.Backing{}); v != 1 || ev != nil {
		t.Fatalf("disabled: %v %v", v, ev)
	}
	t.Setenv("DISABLE_AUTHZ", "")

	// Not initialized.
	if v, ev := Check(ctx, base); v != -1 || ev.(error).Error() != "authz not initialized" {
		t.Fatalf("not initialized: %v %v", v, ev)
	}

	// Claim passthrough: struct, pointer, nil.
	globalPolicy = func(c toulmin.Context, b toulmin.Backing) (float64, any) {
		v, _ := b.Get(c, "claim")
		if ptr, ok := v.(*claim); ok {
			v = *ptr
		}
		if v == good {
			return 1, nil
		}
		return -1, nil
	}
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

	globalPolicy = func(c toulmin.Context, b toulmin.Backing) (float64, any) {
		owners, _ := toulmin.Arg[map[string]map[string]any](c, b, "owners")
		id, _ := toulmin.Arg[string](c, b, "resource-id")
		claims, _ := toulmin.Arg[map[string]any](c, b, "claim")
		if owners["gig"][id] == claims["user_id"] {
			return 1, nil
		}
		return -1, nil
	}
	owned := toulmin.Backing{in("action", "AcceptProposal"), in("resource", "gig"), in("resource-id", "99"),
		in("claim", map[string]any{"user_id": int64(42)}),
		in("owners", map[string]map[string]any{"gig": {"99": int64(42)}})}
	if v, ev := Check(ctx, owned); v != 1 || ev != nil {
		t.Fatalf("owner allow: %v %v", v, ev)
	}

}
