use std::any::Any;

use serde_json::{Map, Value};

use crate::internal::to_json;

/// 넘겨받은 claims를 JSON 객체로 바꾼다(Go `claimsToMap`). 정수는 정수 그대로 남아 2^53을
/// 넘는 ID도 정확히 서명된다. 없음(`None`)이나 JSON null은 빈 객체, JSON 객체가 아닌 값과
/// JSON으로 못 바꾸는 값은 오류다.
pub(super) fn claims_to_map(claims: Option<&dyn Any>) -> Result<Map<String, Value>, String> {
    let Some(claims) = claims else {
        return Ok(Map::new());
    };
    match to_json(claims)? {
        Value::Null => Ok(Map::new()),
        Value::Object(m) => Ok(m),
        other => Err(format!(
            "json: cannot unmarshal {} into Go value of type jwt.MapClaims",
            json_kind(&other)
        )),
    }
}

fn json_kind(v: &Value) -> &'static str {
    match v {
        Value::Bool(_) => "bool",
        Value::Number(_) => "number",
        Value::String(_) => "string",
        Value::Array(_) => "array",
        _ => "object",
    }
}
