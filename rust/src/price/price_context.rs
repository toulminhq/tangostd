use std::any::Any;
use std::rc::Rc;

use super::{Coupon, Promotion};
use crate::internal::{nil, AnyMap};

/// 요청마다 바뀌는 가격 사실(Go `PriceContext`). `user`(Go `any`)의 nil은 `()`다.
#[derive(Clone)]
pub struct PriceContext {
    pub user: Rc<dyn Any>,
    pub membership: String,
    pub coupons: Vec<Coupon>,
    pub promotions: Vec<Promotion>,
    pub metadata: AnyMap,
}

impl Default for PriceContext {
    fn default() -> Self {
        PriceContext {
            user: nil(),
            membership: String::new(),
            coupons: Vec::new(),
            promotions: Vec::new(),
            metadata: AnyMap::new(),
        }
    }
}
