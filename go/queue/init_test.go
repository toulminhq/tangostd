//ff:func feature=queue type=util control=sequence
//ff:what TestInit — memory 는 초기화되고, 다른 백엔드 이름은 오류
package queue

import (
	"context"
	"testing"
)

func TestInit(t *testing.T) {
	Close()
	defer Close()
	if err := Init(context.Background(), "postgres"); err == nil {
		t.Fatal("postgres: want error")
	}
	if inited {
		t.Fatal("failed Init must not initialize")
	}
	if err := Init(context.Background(), "memory"); err != nil {
		t.Fatal(err)
	}
	if !inited || handlers == nil || backend == nil {
		t.Fatal("memory: state not set")
	}
}
