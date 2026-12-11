use std::any::Any;
use std::collections::HashMap;
use std::rc::Rc;

use super::{FileData, Kind};

/// 워크플로가 예약 ctx 키 "response"에 짓는 응답(Go `Value`; [`from`](super::from)으로 읽는다).
/// 응답 종류 do(`json`, `json_status`, `no_content`, `redirect`, `file`)는 `kind`를 정하고
/// `status`, `body`, `location`, `file`을 바꾼다. `header`와 `cookie`/`clear_cookie`는
/// `headers`와 `cookies`에 더하고, 모든 do가 이 둘을 남기므로 부르는 순서와 무관하다.
///
/// `status` 0은 호스트가 연산의 OpenAPI 성공 상태로 답한다는 뜻이다. `body`는 `Kind::Json`일 때,
/// `location`은 `Kind::Redirect`일 때, `file`은 `Kind::File`일 때 차 있다.
#[derive(Debug, Clone, Default)]
pub struct Value {
    pub kind: Kind,
    pub status: i64,
    pub body: Option<HashMap<String, Rc<dyn Any>>>,
    pub location: String,
    pub file: FileData,
    /// 헤더 이름(정규형, 예: "X-Request-Id")별 값들(Go `http.Header`).
    pub headers: HashMap<String, Vec<String>>,
    pub cookies: Vec<Cookie>,
}

/// 응답의 Set-Cookie 하나(Go `*http.Cookie` 중 이 패키지가 쓰는 필드). `max_age` 0은 세션 쿠키,
/// 음수는 지우기(Max-Age=0으로 쓴다)다.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Cookie {
    pub name: String,
    pub value: String,
    pub path: String,
    pub domain: String,
    pub max_age: i64,
    pub secure: bool,
    pub http_only: bool,
    pub same_site: SameSite,
}

/// 쿠키의 SameSite 속성(Go `http.SameSite`).
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum SameSite {
    #[default]
    Lax,
    Strict,
    None,
}
