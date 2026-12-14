use std::{any::Any, error::Error, rc::Rc};
use toulmin::{arg, Context, Spec};

pub fn matches_pattern(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let evaluate = || -> Result<(bool, Rc<dyn Any>), Box<dyn Error>> {
        let v = arg::<String>(ctx, specs, "value")?;
        let pattern = arg::<String>(ctx, specs, "pattern")?;
        Ok((regex::Regex::new(&pattern)?.is_match(&v), Rc::new(v)))
    };
    Ok(match evaluate() {
        Ok((yes, ev)) => (if yes { 1.0 } else { -1.0 }, Some(ev)),
        Err(err) => (-1.0, Some(Rc::new(err))),
    })
}
