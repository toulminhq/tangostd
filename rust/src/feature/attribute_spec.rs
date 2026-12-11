use std::any::Any;
use std::fmt;
use std::rc::Rc;

use crate::internal::{fmt_v, nil};

/// 속성 키·값 기준(Go `AttributeSpec`). `value`(Go `any`)의 nil은 `()`다.
#[derive(Clone)]
pub struct AttributeSpec {
    /// 속성 키.
    pub key: String,
    /// 맞춰 볼 속성 값.
    pub value: Rc<dyn Any>,
}

impl Default for AttributeSpec {
    fn default() -> Self {
        AttributeSpec {
            key: String::new(),
            value: nil(),
        }
    }
}

impl fmt::Debug for AttributeSpec {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_struct("AttributeSpec")
            .field("key", &self.key)
            .field("value", &fmt_v(self.value.as_ref()))
            .finish()
    }
}
