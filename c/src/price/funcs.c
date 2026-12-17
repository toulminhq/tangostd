#define _POSIX_C_SOURCE 200809L
#include <tangostd/price.h>

/* Funcs — price 패키지의 TANGO 호출 함수 */
static const toulmin_func_entry entries[] = {
    {"CalculateDiscount", NULL, tangostd_price_calculate_discount, "\nin:\n  base-price: float64\n  discount: \"*DiscountSpec\"\nout:\n  item: map[string]any\n"},
    {"SumDiscounts", NULL, tangostd_price_sum_discounts, "\nin:\n  items: \"[]any\"\nout:\n  total: float64\n  applied: \"[]*DiscountSpec\"\n"},
    {"CapDiscount", NULL, tangostd_price_cap_discount, "\nin:\n  base-price: float64\n  total: float64\n  cap: float64\nout:\n  discount: float64\n  final: float64\n"},
    {"HasCoupon", tangostd_price_has_coupon, NULL, "\n"
                                                   "in:\n"
                                                   "  base-price: float64\n"
                                                   "  coupons: \"[]Coupon\"\n"
                                                   "  discount: \"*DiscountSpec\"\n"},
    {"IsMemberLevel", tangostd_price_is_member_level, NULL, "\n"
                                                            "in:\n"
                                                            "  membership: string\n"
                                                            "  level: string\n"
                                                            "  discount: \"*DiscountSpec\"\n"},
    {"HasActivePromotion", tangostd_price_has_active_promotion, NULL, "\n"
                                                                      "in:\n"
                                                                      "  promotions: \"[]Promotion\"\n"
                                                                      "  discount: \"*DiscountSpec\"\n"},
    {"IsAlreadyDiscounted", tangostd_price_is_already_discounted, NULL, "\n"
                                                                        "in:\n"
                                                                        "  request-metadata: map[string]any\n"},
    {"IsBulkOrder", tangostd_price_is_bulk_order, NULL, "\n"
                                                        "in:\n"
                                                        "  quantity: int64\n"
                                                        "  min-quantity: int64\n"},
};

const toulmin_registry tangostd_price_funcs = {entries, sizeof entries / sizeof entries[0]};
