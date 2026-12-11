//ff:func feature=authz type=util control=sequence
//ff:what Init — 글로벌 인가 상태를 초기화한다 (OPA 정책 로딩과 ownership 매핑 저장; DB 접근 없음)
package authz

import (
	"fmt"
	"os"
)

var globalPolicy string
var globalOwnerships []OwnershipMapping

// Init initializes the global authz state by loading the OPA policy from
// policyPath, or from OPA_POLICY_PATH when policyPath is empty. When
// DISABLE_AUTHZ=1, Init only stores ownerships — Check also short-circuits
// to allow.
//
// Ownership lookups are the caller's responsibility (Check's owners input).
// ownerships is kept as a meta-table that validators and codegen can read
// through Ownerships; Check itself never queries a database.
func Init(policyPath string, ownerships []OwnershipMapping) error {
	globalOwnerships = ownerships

	if os.Getenv("DISABLE_AUTHZ") == "1" {
		return nil
	}

	if policyPath == "" {
		policyPath = os.Getenv("OPA_POLICY_PATH")
	}
	if policyPath == "" {
		return fmt.Errorf("OPA policy path is required (pass argument or set OPA_POLICY_PATH; set DISABLE_AUTHZ=1 to skip)")
	}

	policyData, err := os.ReadFile(policyPath)
	if err != nil {
		return fmt.Errorf("read OPA policy %s: %w", policyPath, err)
	}

	globalPolicy = string(policyData)
	return nil
}
