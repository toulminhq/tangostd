use std::{any::Any, error::Error, rc::Rc};
use toulmin::{arg, Context, Spec};

use crate::internal::{fact_rc, AnyList};
pub fn has_duplicates(
    ctx: &dyn Context,
    specs: &[Rc<dyn Spec>],
) -> Result<(f64, Option<Rc<dyn Any>>), Box<dyn Error>> {
    let evaluate = || -> Result<(bool, Option<Rc<dyn Any>>), Box<dyn Error>> {
        let v = arg::<Rc<dyn Any>>(ctx, specs, "list")?;
        let mut seen = std::collections::HashSet::new();
        let mut first = None;
        let list: Vec<&String> = if let Some(xs) = v.downcast_ref::<AnyList>() {
            xs.iter()
                .enumerate()
                .map(|(i, x)| {
                    x.downcast_ref::<String>()
                        .ok_or_else(|| format!("expression: list[{i}] must be a string"))
                })
                .collect::<Result<_, _>>()?
        } else {
            v.downcast_ref::<Vec<String>>()
                .ok_or("expression: list must contain strings")?
                .iter()
                .collect()
        };
        for name in list {
            if !seen.insert(name) {
                first = Some(name);
                break;
            }
        }
        Ok((
            first.is_some(),
            fact_rc(
                Rc::new("list".to_string()),
                Rc::new("duplicate string".to_string()),
                first.map_or_else(crate::internal::nil, |s| Rc::new(s.clone())),
            ),
        ))
    };
    Ok(match evaluate() {
        Ok((yes, ev)) => (if yes { 1.0 } else { -1.0 }, ev),
        Err(err) => (-1.0, Some(Rc::new(err))),
    })
}
