use std::sync::LazyLock;

use serde_json::Value;
use ureq::http::Uri;
use ureq::Agent;

use super::allowed_tokeninfo_url::allowed_tokeninfo_url;
use super::consts::{MAX_BODY_LEN, REQUEST_TIMEOUT};
use super::tokeninfo::Tokeninfo;

/// tokeninfo 요청을 보내는 클라이언트. 호출 하나를 5초로 끊고, 200이 아닌 상태도 응답으로
/// 받아 아래에서 오류로 바꾼다.
static AGENT: LazyLock<Agent> = LazyLock::new(|| {
    Agent::config_builder()
        .timeout_global(Some(REQUEST_TIMEOUT))
        .http_status_as_error(false)
        .build()
        .new_agent()
});

/// Google(base)에 token의 서명과 만료를 확인받는다(Go `getTokeninfo`). token은 이미 JWT
/// 꼴(is_jwt_shape)이어야 하므로 쿼리에 그대로 넣는다. base는 https이거나 루프백 호스트의
/// http여야 한다(allowed_tokeninfo_url). 전송 오류, 200이 아닌 상태, MAX_BODY_LEN 바이트
/// 안에 풀리지 않는 본문은 오류다.
pub(super) fn get_tokeninfo(base: &str, token: &str) -> Result<Tokeninfo, String> {
    let url = format!("{base}/tokeninfo?id_token={token}");
    let uri: Uri = url.parse().map_err(|e| format!("parse {url:?}: {e}"))?;
    if !allowed_tokeninfo_url(&uri) {
        return Err(format!(
            "google tokeninfo: base {base:?} is neither https nor a loopback http address"
        ));
    }
    let mut resp = AGENT.get(uri).call().map_err(|e| e.to_string())?;
    let status = resp.status().as_u16();
    if status != 200 {
        return Err(format!("google tokeninfo: status {status}"));
    }
    let body = resp
        .body_mut()
        .with_config()
        .limit(MAX_BODY_LEN)
        .read_to_vec()
        .map_err(|e| format!("google tokeninfo: decode: {e}"))?;
    decode(&body).map_err(|e| format!("google tokeninfo: decode: {e}"))
}

/// Go `json.Decoder.Decode(&info)`처럼 첫 JSON 값을 읽는다. null이나 없는 필드는 "", 문자열이
/// 아닌 필드는 오류다.
fn decode(body: &[u8]) -> Result<Tokeninfo, String> {
    let v = match serde_json::Deserializer::from_slice(body)
        .into_iter::<Value>()
        .next()
    {
        Some(r) => r.map_err(|e| e.to_string())?,
        None => return Err("EOF".into()),
    };
    let obj = match v {
        Value::Null => return Ok(Tokeninfo::default()),
        Value::Object(m) => m,
        other => return Err(format!("cannot unmarshal {other} into tokeninfo")),
    };
    let field = |key: &str| match obj.get(key) {
        None | Some(Value::Null) => Ok(String::new()),
        Some(Value::String(s)) => Ok(s.clone()),
        Some(other) => Err(format!(
            "cannot unmarshal {other} into field {key} of type string"
        )),
    };
    Ok(Tokeninfo {
        iss: field("iss")?,
        aud: field("aud")?,
        sub: field("sub")?,
        email: field("email")?,
        email_verified: field("email_verified")?,
        exp: field("exp")?,
        name: field("name")?,
    })
}
