use std::any::Any;
use std::rc::Rc;

use serde_json::Value;

use crate::internal::{nil, AnyList, AnyMap};

/// JSON 값을 Go `any` 꼴로 바꾼다(Go `plainNumbers`). 맞는 정수는 `i64`, 그 밖의 수는
/// `f64`, 객체는 [`AnyMap`], 배열은 [`AnyList`], null은 nil이다.
pub(super) fn plain_numbers(v: &Value) -> Rc<dyn Any> {
    match v {
        Value::Null => nil(),
        Value::Bool(b) => Rc::new(*b),
        Value::Number(n) => match n.as_i64() {
            Some(i) => Rc::new(i),
            None => Rc::new(n.as_f64().unwrap_or(0.0)),
        },
        Value::String(s) => Rc::new(s.clone()),
        Value::Array(a) => Rc::new(a.iter().map(plain_numbers).collect::<AnyList>()),
        Value::Object(o) => Rc::new(
            o.iter()
                .map(|(k, e)| (k.clone(), plain_numbers(e)))
                .collect::<AnyMap>(),
        ),
    }
}
