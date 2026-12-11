//ff:func feature=mail type=util control=sequence
//ff:what serveFakeSMTP — test helper: a one-connection SMTP server on 127.0.0.1 that captures DATA
package mail

import (
	"bufio"
	"fmt"
	"net"
	"strings"
	"testing"
)

// serveFakeSMTP accepts one SMTP session on 127.0.0.1 (advertises only AUTH
// PLAIN, so no STARTTLS), answers each command with success, and sends the DATA
// lines it received on the returned channel when the client quits.
func serveFakeSMTP(t *testing.T) (host string, port int64, got <-chan string) {
	t.Helper()
	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(func() { ln.Close() })
	ch := make(chan string, 1)
	go func() {
		conn, err := ln.Accept()
		if err != nil {
			return
		}
		defer conn.Close()
		var data strings.Builder
		fmt.Fprint(conn, "220 fake\r\n")
		r := bufio.NewScanner(conn)
		for r.Scan() {
			line := r.Text()
			cmd := strings.ToUpper(strings.SplitN(line, " ", 2)[0])
			switch {
			case cmd == "QUIT":
				fmt.Fprint(conn, "221 bye\r\n")
				ch <- data.String()
				return
			case cmd == "EHLO":
				fmt.Fprint(conn, "250-fake\r\n250 AUTH PLAIN\r\n")
			case cmd == "AUTH":
				fmt.Fprint(conn, "235 ok\r\n")
			case cmd == "DATA":
				fmt.Fprint(conn, "354 go\r\n")
			case line == "." || cmd == "MAIL" || cmd == "RCPT":
				fmt.Fprint(conn, "250 ok\r\n")
			default:
				data.WriteString(line + "\n")
			}
		}
	}()
	addr := ln.Addr().(*net.TCPAddr)
	return "127.0.0.1", int64(addr.Port), ch
}
