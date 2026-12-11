/// Google tokeninfo 끝점이 돌려주는 JSON 본문(Go `tokeninfo`). 거기서는 클레임이 모두
/// 문자열이다(email_verified는 "true"/"false", exp는 Unix 초).
#[derive(Debug, Clone, Default, PartialEq)]
pub(super) struct Tokeninfo {
    pub iss: String,
    pub aud: String,
    pub sub: String,
    pub email: String,
    pub email_verified: String,
    pub exp: String,
    pub name: String,
}
