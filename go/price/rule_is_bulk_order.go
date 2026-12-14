//ff:func feature=price type=rule control=sequence
//ff:what IsBulkOrder — rule: 주문 수량(quantity)이 기준 최소 수량 이상이면 +1, 아니면 -1
package price

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsBulkOrder is a rule: +1 when quantity is at or above the minimum
// quantity, -1 otherwise. The minimum is the MinQuantity of a typed
// *BulkOrderSpec when one is attached (타입 Spec BulkOrderSpec로도 받는다),
// else the min-quantity input. Both numbers may be int64 (TANGO literal),
// int or float64. A missing or mistyped input is -1 with the input error as
// evidence.
func IsBulkOrder(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	q, err := numArg(ctx, backing, "quantity")
	if err != nil {
		return -1, err
	}
	var minQty float64
	if bs, ok := backing.Find("BulkOrderSpec").(*BulkOrderSpec); ok {
		minQty = float64(bs.MinQuantity)
	} else if minQty, err = numArg(ctx, backing, "min-quantity"); err != nil {
		return -1, err
	}
	if q < minQty {
		return -1, nil
	}
	return 1, nil
}
