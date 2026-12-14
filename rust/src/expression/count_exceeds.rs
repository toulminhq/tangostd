use crate::internal::{fact_rc, AnyList, AnyMap};
use std::collections::HashMap;
use std::{any::Any, error::Error, rc::Rc};
use toulmin::{arg, Context, Spec};
pub fn count_exceeds(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let evaluate = || -> Result<(bool, Option<Rc<dyn Any>>), Box<dyn Error>> {
        let v = arg::<Rc<dyn Any>>(ctx, specs, "value")?;
        let max = arg::<i64>(ctx, specs, "max")?;
        if max < 0 {
            return Err("expression: max must be nonnegative".into());
        }
        macro_rules! length {
            ($($t:ty),*) => {
                None::<usize>$(.or_else(||v.downcast_ref::<$t>().map(|x|x.len())))*
            }
        }
        let count=length!(
            AnyMap,HashMap<String,bool>,HashMap<String,String>,HashMap<String,i64>,HashMap<String,()>,
            AnyList,Vec<String>,Vec<&'static str>,Vec<AnyMap>,Vec<AnyList>,Vec<bool>,
            Vec<i8>,Vec<i16>,Vec<i32>,Vec<i64>,Vec<isize>,Vec<u8>,Vec<u16>,Vec<u32>,Vec<u64>,Vec<usize>,Vec<f32>,Vec<f64>
        ).ok_or("expression: value must be a list or map")? as i64;
        Ok((
            count > max,
            fact_rc(
                Rc::new("value".to_string()),
                Rc::new(format!("count exceeds {max}")),
                Rc::new(count),
            ),
        ))
    };
    Ok(match evaluate() {
        Ok((yes, ev)) => (if yes { 1.0 } else { -1.0 }, ev),
        Err(err) => (-1.0, Some(Rc::new(err))),
    })
}
