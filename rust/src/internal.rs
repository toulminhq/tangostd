//! 패키지들이 함께 쓰는 내부 도우미(공개 API 아님). Go `any` 값은 `Rc<dyn Any>`로 다룬다:
//! nil은 `()`, `map[string]any`는 [`AnyMap`], `[]any`는 [`AnyList`], 문자열은 `String`,
//! 정수는 `i64`(Go `int`·`int64`), 실수는 `f64`.

use std::any::Any;
use std::collections::{BTreeMap, HashMap};
use std::rc::Rc;

use toulmin::Fact;

/// Go `map[string]any`.
pub(crate) type AnyMap = HashMap<String, Rc<dyn Any>>;
/// Go `[]any`.
pub(crate) type AnyList = Vec<Rc<dyn Any>>;

/// Go nil 값.
pub(crate) fn nil() -> Rc<dyn Any> {
    Rc::new(())
}

/// 값이 nil(`()`)인지.
pub(crate) fn is_nil(v: &dyn Any) -> bool {
    v.is::<()>()
}

/// 규칙 증거로 쓰는 `toulmin::Fact`(Go `toulmin.Fact{Where, Expected, Actual}`)를 만든다.
pub(crate) fn fact_rc(
    r#where: Rc<dyn Any>,
    expected: Rc<dyn Any>,
    actual: Rc<dyn Any>,
) -> Option<Rc<dyn Any>> {
    Some(Rc::new(Fact {
        r#where,
        expected,
        actual,
    }))
}

/// Go 형 이름(`%T`와 같은 꼴). 모르는 형은 `"unknown"`.
pub(crate) fn type_name(v: &dyn Any) -> &'static str {
    macro_rules! names {
        ($($t:ty => $n:expr),* $(,)?) => {
            $(if v.is::<$t>() { return $n; })*
        };
    }
    names!(
        () => "<nil>",
        String => "string",
        &'static str => "string",
        bool => "bool",
        i64 => "int64",
        i32 => "int32",
        i16 => "int16",
        i8 => "int8",
        isize => "int",
        u64 => "uint64",
        u32 => "uint32",
        u16 => "uint16",
        u8 => "uint8",
        usize => "uint",
        f64 => "float64",
        f32 => "float32",
        AnyMap => "map[string]any",
        AnyList => "[]any",
        Vec<String> => "[]string",
        Vec<i64> => "[]int64",
        Vec<f64> => "[]float64",
        Vec<u8> => "[]uint8",
        HashMap<String, String> => "map[string]string",
        serde_json::Value => "json.Value",
    );
    "unknown"
}

/// Go `strconv.FormatFloat(f, 'g', -1, bits)`(`%v`의 실수 꼴): 가장 짧은 자릿수로,
/// 지수가 -4보다 작거나 6 이상이면 `e±dd` 꼴.
pub(crate) fn fmt_float(f: f64, bits32: bool) -> String {
    if f.is_nan() {
        return "NaN".into();
    }
    if f.is_infinite() {
        return if f > 0.0 {
            "+Inf".into()
        } else {
            "-Inf".into()
        };
    }
    if f == 0.0 {
        return if f.is_sign_negative() {
            "-0".into()
        } else {
            "0".into()
        };
    }
    // 가장 짧은 지수 꼴: "d.ddde±x"
    let e = if bits32 {
        format!("{:e}", f as f32)
    } else {
        format!("{f:e}")
    };
    let (mant, exp) = e.split_once('e').unwrap_or((&e, "0"));
    let exp: i32 = exp.parse().unwrap_or(0);
    if !(-4..6).contains(&exp) {
        let sign = if exp < 0 { '-' } else { '+' };
        return format!("{mant}e{sign}{:02}", exp.abs());
    }
    if bits32 {
        format!("{}", f as f32)
    } else {
        format!("{f}")
    }
}

/// Go `fmt.Sprintf("%v", v)`의 꼴. 숫자·문자열·bool·nil·목록·map(키 정렬)을 다룬다.
/// `serde_json::Value`는 Go가 그 값을 `any`로 풀었을 때의 `%v` 꼴로 쓴다.
pub(crate) fn fmt_v(v: &dyn Any) -> String {
    if v.is::<()>() {
        return "<nil>".into();
    }
    if let Some(s) = v.downcast_ref::<String>() {
        return s.clone();
    }
    if let Some(s) = v.downcast_ref::<&'static str>() {
        return s.to_string();
    }
    if let Some(b) = v.downcast_ref::<bool>() {
        return b.to_string();
    }
    if let Some(f) = v.downcast_ref::<f64>() {
        return fmt_float(*f, false);
    }
    if let Some(f) = v.downcast_ref::<f32>() {
        return fmt_float(*f as f64, true);
    }
    macro_rules! ints {
        ($($t:ty),*) => {
            $(if let Some(x) = v.downcast_ref::<$t>() { return x.to_string(); })*
        };
    }
    ints!(i64, i32, i16, i8, isize, u64, u32, u16, u8, usize);
    if let Some(r) = v.downcast_ref::<Rc<dyn Any>>() {
        return fmt_v(r.as_ref());
    }
    if let Some(l) = v.downcast_ref::<AnyList>() {
        let parts: Vec<String> = l.iter().map(|x| fmt_v(x.as_ref())).collect();
        return format!("[{}]", parts.join(" "));
    }
    if let Some(l) = v.downcast_ref::<Vec<String>>() {
        return format!("[{}]", l.join(" "));
    }
    if let Some(l) = v.downcast_ref::<Vec<i64>>() {
        let parts: Vec<String> = l.iter().map(|x| x.to_string()).collect();
        return format!("[{}]", parts.join(" "));
    }
    if let Some(l) = v.downcast_ref::<Vec<f64>>() {
        let parts: Vec<String> = l.iter().map(|x| fmt_float(*x, false)).collect();
        return format!("[{}]", parts.join(" "));
    }
    if let Some(l) = v.downcast_ref::<Vec<u8>>() {
        let parts: Vec<String> = l.iter().map(|x| x.to_string()).collect();
        return format!("[{}]", parts.join(" "));
    }
    if let Some(m) = v.downcast_ref::<AnyMap>() {
        let sorted: BTreeMap<&String, &Rc<dyn Any>> = m.iter().collect();
        let parts: Vec<String> = sorted
            .iter()
            .map(|(k, x)| format!("{k}:{}", fmt_v(x.as_ref())))
            .collect();
        return format!("map[{}]", parts.join(" "));
    }
    if let Some(m) = v.downcast_ref::<HashMap<String, String>>() {
        let sorted: BTreeMap<&String, &String> = m.iter().collect();
        let parts: Vec<String> = sorted.iter().map(|(k, x)| format!("{k}:{x}")).collect();
        return format!("map[{}]", parts.join(" "));
    }
    if let Some(j) = v.downcast_ref::<serde_json::Value>() {
        return fmt_v(from_json(j).as_ref());
    }
    format!("<{}>", type_name(v))
}

/// Go `encoding/json`이 값을 쓰는 것처럼 `serde_json::Value`로 바꾼다. 정수로 떨어지는
/// f64는 Go처럼 소수점 없이(`3`) 쓴다. 모르는 형은 오류.
pub(crate) fn to_json(v: &dyn Any) -> Result<serde_json::Value, String> {
    use serde_json::Value as J;
    if v.is::<()>() {
        return Ok(J::Null);
    }
    if let Some(j) = v.downcast_ref::<J>() {
        return Ok(j.clone());
    }
    if let Some(r) = v.downcast_ref::<Rc<dyn Any>>() {
        return to_json(r.as_ref());
    }
    if let Some(s) = v.downcast_ref::<String>() {
        return Ok(J::String(s.clone()));
    }
    if let Some(s) = v.downcast_ref::<&'static str>() {
        return Ok(J::String(s.to_string()));
    }
    if let Some(b) = v.downcast_ref::<bool>() {
        return Ok(J::Bool(*b));
    }
    if let Some(f) = as_float_only(v) {
        return float_json(f);
    }
    macro_rules! ints {
        ($($t:ty),*) => {
            $(if let Some(x) = v.downcast_ref::<$t>() { return Ok(J::from(*x)); })*
        };
    }
    ints!(i64, i32, i16, i8, isize, u64, u32, u16, u8, usize);
    if let Some(l) = v.downcast_ref::<AnyList>() {
        return l
            .iter()
            .map(|x| to_json(x.as_ref()))
            .collect::<Result<Vec<_>, _>>()
            .map(J::Array);
    }
    if let Some(l) = v.downcast_ref::<Vec<String>>() {
        return Ok(J::Array(l.iter().map(|s| J::String(s.clone())).collect()));
    }
    if let Some(l) = v.downcast_ref::<Vec<i64>>() {
        return Ok(J::Array(l.iter().map(|x| J::from(*x)).collect()));
    }
    if let Some(l) = v.downcast_ref::<Vec<f64>>() {
        return l
            .iter()
            .map(|x| float_json(*x))
            .collect::<Result<Vec<_>, _>>()
            .map(J::Array);
    }
    if let Some(m) = v.downcast_ref::<AnyMap>() {
        let mut out = serde_json::Map::new();
        for (k, x) in m {
            out.insert(k.clone(), to_json(x.as_ref())?);
        }
        return Ok(J::Object(out));
    }
    if let Some(m) = v.downcast_ref::<HashMap<String, String>>() {
        return Ok(J::Object(
            m.iter()
                .map(|(k, x)| (k.clone(), J::String(x.clone())))
                .collect(),
        ));
    }
    Err(format!("json: unsupported type: {}", type_name(v)))
}

fn as_float_only(v: &dyn Any) -> Option<f64> {
    if let Some(f) = v.downcast_ref::<f64>() {
        return Some(*f);
    }
    v.downcast_ref::<f32>().map(|f| *f as f64)
}

fn float_json(f: f64) -> Result<serde_json::Value, String> {
    if !f.is_finite() {
        return Err(format!("json: unsupported value: {}", fmt_float(f, false)));
    }
    if f.fract() == 0.0 && f.abs() < 1e21 && f.abs() <= i64::MAX as f64 {
        return Ok(serde_json::Value::from(f as i64));
    }
    Ok(serde_json::Value::from(f))
}

/// Go `json.Unmarshal`이 `any`에 푸는 것처럼 바꾼다: 객체 → [`AnyMap`], 배열 → [`AnyList`],
/// 숫자 → `f64`, null → nil.
pub(crate) fn from_json(j: &serde_json::Value) -> Rc<dyn Any> {
    use serde_json::Value as J;
    match j {
        J::Null => nil(),
        J::Bool(b) => Rc::new(*b),
        J::Number(n) => Rc::new(n.as_f64().unwrap_or(0.0)),
        J::String(s) => Rc::new(s.clone()),
        J::Array(a) => Rc::new(a.iter().map(from_json).collect::<AnyList>()),
        J::Object(o) => Rc::new(
            o.iter()
                .map(|(k, v)| (k.clone(), from_json(v)))
                .collect::<AnyMap>(),
        ),
    }
}

/// Go `json.Marshal`(키 정렬, 정수 실수는 소수점 없이).
pub(crate) fn marshal(v: &dyn Any) -> Result<String, String> {
    to_json(v).map(|j| j.to_string())
}

#[cfg(test)]
pub(crate) mod testutil {
    //! 시험 도우미: spec과 ctx를 짧게 만든다.
    use std::any::Any;
    use std::rc::Rc;

    use toulmin::{Context, InSpec, MapContext, OutSpec, Spec};

    /// 값 입력 `InSpec{Name, Value}`.
    pub(crate) fn lit(name: &str, v: impl Any) -> Rc<dyn Spec> {
        Rc::new(InSpec {
            name: name.into(),
            value: Rc::new(v),
            ..Default::default()
        })
    }

    /// 이미 `Rc<dyn Any>`인 값 입력.
    pub(crate) fn lit_rc(name: &str, v: Rc<dyn Any>) -> Rc<dyn Spec> {
        Rc::new(InSpec {
            name: name.into(),
            value: v,
            ..Default::default()
        })
    }

    /// 경로 입력 `InSpec{Name, Path}`.
    pub(crate) fn at(name: &str, path: &[&str]) -> Rc<dyn Spec> {
        Rc::new(InSpec {
            name: name.into(),
            path: path.iter().map(|s| s.to_string()).collect(),
            ..Default::default()
        })
    }

    /// 출력 `OutSpec{Name, Path}`.
    pub(crate) fn out(name: &str, path: &[&str]) -> Rc<dyn Spec> {
        Rc::new(OutSpec {
            name: name.into(),
            path: path.iter().map(|s| s.to_string()).collect(),
        })
    }

    /// 키·값 쌍으로 채운 ctx.
    pub(crate) fn ctx_of(items: Vec<(&str, Rc<dyn Any>)>) -> MapContext {
        let ctx = MapContext::new();
        for (k, v) in items {
            ctx.set(k, v);
        }
        ctx
    }

    /// ctx에서 꺼내 형을 맞춰 복사한다.
    pub(crate) fn get<T: Clone + 'static>(ctx: &dyn Context, key: &str) -> Option<T> {
        ctx.get(key).and_then(|v| v.downcast_ref::<T>().cloned())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_fmt_float_like_go() {
        for (f, want) in [
            (5.0, "5"),
            (0.5, "0.5"),
            (123456.0, "123456"),
            (1234567.0, "1.234567e+06"),
            (1e8, "1e+08"),
            (0.0001, "0.0001"),
            (0.00001, "1e-05"),
            (-2.5, "-2.5"),
            (f64::NAN, "NaN"),
            (f64::INFINITY, "+Inf"),
            (f64::NEG_INFINITY, "-Inf"),
        ] {
            assert_eq!(fmt_float(f, false), want, "{f}");
        }
        assert_eq!(fmt_float(0.1f32 as f64, true), "0.1");
    }

    #[test]
    fn test_fmt_v() {
        let m: AnyMap = [
            ("b".to_string(), Rc::new(2i64) as Rc<dyn Any>),
            ("a".to_string(), Rc::new("x".to_string()) as Rc<dyn Any>),
        ]
        .into();
        assert_eq!(fmt_v(&m), "map[a:x b:2]");
        let l: AnyList = vec![Rc::new(1i64), nil(), Rc::new(true)];
        assert_eq!(fmt_v(&l), "[1 <nil> true]");
        assert_eq!(fmt_v(&vec!["a".to_string(), "b".to_string()]), "[a b]");
        assert_eq!(fmt_v(&()), "<nil>");
    }

    #[test]
    fn test_json_round_trip() {
        let m: AnyMap = [
            ("n".to_string(), Rc::new(3.0f64) as Rc<dyn Any>),
            ("s".to_string(), Rc::new("x".to_string()) as Rc<dyn Any>),
            ("z".to_string(), nil()),
        ]
        .into();
        assert_eq!(marshal(&m).unwrap(), r#"{"n":3,"s":"x","z":null}"#);
        let back = from_json(&serde_json::from_str(r#"{"n":3,"l":[1,"a"]}"#).unwrap());
        let back = back.downcast_ref::<AnyMap>().unwrap();
        assert_eq!(back["n"].downcast_ref::<f64>(), Some(&3.0));
        assert_eq!(fmt_v(back["l"].as_ref()), "[1 a]");
        assert!(marshal(&f64::NAN).is_err());
        assert!(marshal(&std::time::Duration::ZERO).is_err());
    }
}

/// An empty graph denies. Preserve traces of all applicable warrants.
pub(crate) fn active_verdict(results: Vec<toulmin::EvalResult>) -> (f64, Vec<toulmin::TraceEntry>) {
    let verdict = results
        .iter()
        .map(|r| r.verdict)
        .reduce(f64::min)
        .unwrap_or(-1.0);
    (verdict, results.into_iter().flat_map(|r| r.trace).collect())
}

#[test]
fn disputed_warrant_denies_traced_and_plain_decisions() {
    use crate::{feature, moderate, state};
    use toulmin::{Context, Graph, Spec};
    let graph = Graph::new("two");
    graph
        .rule(|_: &dyn Context, _: &[Rc<dyn Spec>]| Ok((true, None)))
        .unwrap();
    let disputed = graph
        .rule(|_: &dyn Context, _: &[Rc<dyn Spec>]| Ok((true, None)))
        .unwrap();
    graph
        .counter(|_: &dyn Context, _: &[Rc<dyn Spec>]| Ok((true, None)))
        .unwrap()
        .attacks(&disputed)
        .unwrap();
    let mut flags = feature::new_flags();
    flags.register("x", graph.clone());
    let user = feature::UserContext::default();
    assert!(!flags.is_enabled("x", &user).unwrap());
    let flag = flags.evaluate_trace("x", &user).unwrap();
    assert!(!flag.enabled && flag.trace.len() >= 3);
    assert_eq!(flag.verdict, 0.0);

    let mut machine = state::new_machine();
    machine.add("a", "go", "b", &graph);
    let req = state::TransitionRequest {
        from: "a".into(),
        to: "b".into(),
        event: "go".into(),
    };
    let ctx = state::TransitionContext {
        current_state: "a".into(),
        user: nil(),
        resource: nil(),
        metadata: AnyMap::new(),
        user_id: String::new(),
        resource_owner_id: String::new(),
    };
    assert_eq!(machine.can(&req, &ctx).unwrap(), 0.0);
    let tr = machine.can_trace(&req, &ctx).unwrap();
    assert_eq!(tr.verdict, 0.0);
    assert!(tr.trace.len() >= 3);

    let review = moderate::new_moderator(graph)
        .review(
            &moderate::Content::default(),
            &moderate::ContentContext::default(),
        )
        .unwrap();
    assert!(review.action == moderate::Action::Block && review.trace.len() >= 3);
    assert_eq!(review.verdict, 0.0);
}
