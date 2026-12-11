/// password-hash가 비었을 때 `verify_password`의 증거(Go `ErrNoPasswordHash`). 증거는
/// 이 글을 담은 `String`이다.
pub const ERR_NO_PASSWORD_HASH: &str = "auth: no password hash";
