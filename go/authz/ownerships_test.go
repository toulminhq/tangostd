//ff:func feature=authz type=util control=sequence
//ff:what TestOwnerships — Init 에 넘긴 ownership 매핑을 그대로 돌려준다
package authz

import "testing"

func TestOwnerships(t *testing.T) {
	defer func() { globalOwnerships = nil }()
	t.Setenv("DISABLE_AUTHZ", "1")
	maps := []OwnershipMapping{
		{Resource: "gig", Table: "gigs", Column: "client_id"},
		{Resource: "proposal", Table: "proposals", Column: "freelancer_id"},
	}
	if err := Init(nil, maps); err != nil {
		t.Fatal(err)
	}
	got := Ownerships()
	if len(got) != 2 || got[1].Column != "freelancer_id" {
		t.Fatalf("got %v", got)
	}
}
