//ff:func feature=mail type=util control=iteration dimension=1
//ff:what TestSendEmail — sends through a fake SMTP server; each missing input and an SMTP failure is an error
package mail

import (
	"net"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSendEmail(t *testing.T) {
	host, port, got := serveFakeSMTP(t)
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	all := toulmin.Backing{in("host", host), in("port", port), in("username", "u"), in("password", "p"),
		in("from", "a@x.test"), in("to", "b@x.test"), in("subject", "Hi"), in("body", "plain body")}
	if err := SendEmail(ctx, all); err != nil {
		t.Fatal(err)
	}
	if msg := <-got; !strings.Contains(msg, "Subject: Hi") || !strings.Contains(msg, "plain body") {
		t.Fatalf("message %q", msg)
	}
	for i := range all {
		backing := append(append(toulmin.Backing{}, all[:i]...), all[i+1:]...)
		backing = append(backing, in(all[i].(toulmin.InSpec).Name, 1.5))
		if err := SendEmail(ctx, backing); err == nil {
			t.Fatalf("expected error for bad %s", all[i].(toulmin.InSpec).Name)
		}
	}
	ln, _ := net.Listen("tcp", "127.0.0.1:0")
	closed := int64(ln.Addr().(*net.TCPAddr).Port)
	ln.Close()
	all[1] = in("port", closed)
	if err := SendEmail(ctx, all); err == nil {
		t.Fatal("expected SMTP error")
	}
}
