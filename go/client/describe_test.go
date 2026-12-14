//ff:func feature=client type=util control=sequence
//ff:what TestDescribe — info map 을 내고, ip·ua 를 자르고, 입력이 없으면 빈 값, 입력 타입 오류는 오류
package client

import (
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestDescribe(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("client", map[string]any{"ip": strings.Repeat("1", 60), "user-agent": "  " + uaSamples[4].ua + " "})
	out := toulmin.OutSpec{Name: "info", Path: []string{"session", "client"}}
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "ip", Path: []string{"client", "ip"}},
		toulmin.InSpec{Name: "user-agent", Path: []string{"client", "user-agent"}},
		out,
	}
	if err := Describe(ctx, backing); err != nil {
		t.Fatal(err)
	}
	s, _ := ctx.Get("session")
	info := s.(map[string]any)["client"].(map[string]any)
	if len(info["ip"].(string)) != 45 || info["user-agent"] != uaSamples[4].ua || info["browser"] != "Safari" || info["os"] != "iOS" || info["device-type"] != "mobile" {
		t.Fatalf("info %v", info)
	}
	if err := Describe(ctx, toulmin.Backing{out}); err != nil {
		t.Fatal(err)
	}
	s, _ = ctx.Get("session")
	if info := s.(map[string]any)["client"].(map[string]any); info["ip"] != "" || info["browser"] != "" || info["device-type"] != "" {
		t.Fatalf("empty info %v", info)
	}
	if err := Describe(ctx, toulmin.Backing{toulmin.InSpec{Name: "ip", Value: int64(1)}}); err == nil {
		t.Fatal("expected ip type error")
	}
	if err := Describe(ctx, toulmin.Backing{toulmin.InSpec{Name: "user-agent", Value: int64(1)}}); err == nil {
		t.Fatal("expected user-agent type error")
	}
}
