//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestHasHeaderRule — HasHeader: HeaderSpec·in header 두 경로, 빈 값·없음, 입력 오류
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasHeaderRule(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("headers", map[string]string{"X-Token": "secret", "X-Empty": ""})
	ctx.Set("bad", "not-a-map")
	headers := toulmin.InSpec{Name: "headers", Path: []string{"headers"}}
	tests := []struct {
		name    string
		specs   toulmin.Specs
		want    float64
		wantErr bool
	}{
		{"HeaderSpec present", toulmin.Specs{headers, &HeaderSpec{Header: "X-Token"}}, 1, false},
		{"HeaderSpec empty value", toulmin.Specs{&HeaderSpec{Header: "X-Empty"}, headers}, -1, false},
		{"HeaderSpec absent", toulmin.Specs{headers, &HeaderSpec{Header: "X-Other"}}, -1, false},
		{"in header present", toulmin.Specs{headers, toulmin.InSpec{Name: "header", Value: "X-Token"}}, 1, false},
		{"in header absent", toulmin.Specs{headers, toulmin.InSpec{Name: "header", Value: "X-Other"}}, -1, false},
		{"headers missing", toulmin.Specs{&HeaderSpec{Header: "X-Token"}}, -1, false},
		{"header missing", toulmin.Specs{headers}, -1, true},
		{"headers wrong type", toulmin.Specs{&HeaderSpec{Header: "X-Token"}, toulmin.InSpec{Name: "headers", Path: []string{"bad"}}}, -1, true},
	}
	for _, tt := range tests {
		got, ev := HasHeader(ctx, tt.specs)
		_, isErr := ev.(error)
		if got != tt.want || isErr != tt.wantErr || (!tt.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", tt.name, got, ev, tt.want, tt.wantErr)
		}
	}
}
