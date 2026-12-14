use crate::internal::fact_rc;
use std::collections::HashMap;
use std::{any::Any, error::Error, rc::Rc};
use toulmin::{arg, Context, Spec};
pub fn has_key(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let evaluate = || -> Result<(bool, Option<Rc<dyn Any>>), Box<dyn Error>> {
        let v = arg::<Rc<dyn Any>>(ctx, specs, "value")?;
        let key = arg::<String>(ctx, specs, "key")?;
        macro_rules! has {
            ($($t:ty),*) => {
                None::<bool>$(.or_else(||v.downcast_ref::<HashMap<String,$t>>().map(|x|x.contains_key(&key))))*
            }
        }
        let found = has!(Rc<dyn Any>, bool, String, i64, ())
            .ok_or("expression: value must be a string keyed map")?;
        Ok((
            found,
            fact_rc(
                Rc::new("value".to_string()),
                Rc::new(format!("has key {key}")),
                Rc::new(found),
            ),
        ))
    };
    Ok(match evaluate() {
        Ok((yes, ev)) => (if yes { 1.0 } else { -1.0 }, ev),
        Err(err) => (-1.0, Some(Rc::new(err))),
    })
}
