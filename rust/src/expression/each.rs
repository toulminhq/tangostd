use crate::internal::{AnyList, AnyMap};
use std::{any::Any, error::Error, rc::Rc};
use toulmin::{arg, Context, DoFn, InSpec, MapContext, Spec};

/// Supply only the current item to each callback, in input order.
pub fn each(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let raw = arg::<Rc<dyn Any>>(ctx, specs, "items")?;
    let call = arg::<DoFn>(ctx, specs, "do")?;
    let args: [Rc<dyn Spec>; 1] = [Rc::new(InSpec {
        name: "item".into(),
        path: vec!["item".into()],
        ..Default::default()
    })];
    let visit = |i: usize, x: Rc<dyn Any>| -> Result<(), Box<dyn Error>> {
        let child = MapContext::new();
        child.set("item", x);
        call(&child, &args).map_err(|e| format!("Each[{i}]: {e}").into())
    };
    if let Some(xs) = raw.downcast_ref::<AnyList>() {
        return xs
            .iter()
            .enumerate()
            .try_for_each(|(i, x)| visit(i, x.clone()));
    }
    macro_rules! vectors {
        ($($t:ty),*) => {$(
            if let Some(xs) = raw.downcast_ref::<Vec<$t>>() {
                return xs.iter().enumerate().try_for_each(|(i, x)| visit(i, Rc::new(x.clone())));
            }
        )*}
    }
    vectors!(
        bool,
        i8,
        i16,
        i32,
        i64,
        isize,
        u8,
        u16,
        u32,
        u64,
        usize,
        f32,
        f64,
        String,
        &'static str,
        AnyMap,
        AnyList
    );
    Err("Each: expected a list".into())
}
