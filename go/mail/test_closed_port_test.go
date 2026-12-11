//ff:func feature=mail type=util control=sequence
//ff:what closedPort — 시험 도우미: 아무도 듣지 않는 127.0.0.1 포트 (보내면 연결이 실패한다)
package mail

import (
	"net"
	"strconv"
	"testing"
)

func closedPort(t *testing.T) string {
	t.Helper()
	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	port := ln.Addr().(*net.TCPAddr).Port
	ln.Close()
	return strconv.Itoa(port)
}
