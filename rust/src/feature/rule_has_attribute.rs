use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, specs_get, Context, Spec};

use super::arg_num::err_as_evidence;
use super::same_attr::same_attr;
use super::spec_of::spec_of;
use super::AttributeSpec;
use crate::internal::AnyMap;

/// attributes에 key가 있고 그 값이 value와 같으면 +1, 아니면 -1(Go `HasAttribute`; 같음은
/// `same_attr`: 같은 기본형이고 같은 값, 목록·map은 늘 다름). key·value는 specs 어디든 있는
/// `AttributeSpec`, 없으면 key·value 입력이다. value는 nil일 수 있다(nil 값으로 있는 속성과 맞음).
/// 입력이 없거나 형이 틀리면 -1이고 그 오류가 증거다.
pub fn has_attribute(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    err_as_evidence((|| {
        let attrs: AnyMap = arg(ctx, specs, "attributes")?;
        let (key, value): (String, Rc<dyn Any>) = match spec_of::<AttributeSpec>(specs) {
            Some(a) => (a.key.clone(), a.value.clone()),
            None => {
                let key: String = arg(ctx, specs, "key")?;
                let Some(value) = specs_get(ctx, specs, "value") else {
                    return Err(format!("feature: missing input {:?}", "value").into());
                };
                (key, value)
            }
        };
        match attrs.get(&key) {
            Some(got) if same_attr(got.as_ref(), value.as_ref()) => Ok((1.0, None)),
            _ => Ok((-1.0, None)),
        }
    })())
}
