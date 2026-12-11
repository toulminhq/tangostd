//ff:func feature=queue type=util control=sequence
//ff:what TestWithTx — WithTx 가 트랜잭션을 실은 새 context 를 돌려주고 원본은 바꾸지 않는다
package queue

import (
	"context"
	"testing"
)

func TestWithTx(t *testing.T) {
	base := context.Background()
	ctx := WithTx(base, "tx1")
	if got := ctx.Value(txKey{}); got != "tx1" {
		t.Fatalf("tx: %v", got)
	}
	if base.Value(txKey{}) != nil {
		t.Fatal("base context changed")
	}
	if WithTx(ctx, nil).Value(txKey{}) != nil {
		t.Fatal("nil tx must clear the transaction")
	}
}
