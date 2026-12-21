use std::collections::HashMap;
use std::sync::LazyLock;

/// `replace_attr`이 쓰는 민감한 속성 키의 기본 맵(Go `DefaultKeys`). 생성된 로거 초기화가 이
/// 맵을 복사해 DDL `-- @sensitive` 열 이름으로 넓힌다.
///
/// 키는 모두 소문자다. `replace_attr`은 들어온 키를 소문자로 바꿔 찾는다. 각 키는 snake_case로,
/// TANGDOWN가 그렇게 부르는 것은 kebab-case로도 적는다(refresh-token, password-hash, secret-enc).
pub static DEFAULT_KEYS: LazyLock<HashMap<String, bool>> = LazyLock::new(|| {
    [
        "password",
        "password_hash",
        "passwordhash",
        "secret",
        "token",
        "access_token",
        "refresh_token",
        "api_key",
        "apikey",
        "ssn",
        "credit_card",
        "cvv",
        "authorization",
        // TANGDOWN 입력·출력 이름은 kebab-case다.
        "password-hash",
        "access-token",
        "refresh-token",
        "api-key",
        "credit-card",
        "id_token",
        "id-token",
        "client_secret",
        "client-secret",
        "private_key",
        "private-key",
        "secret_enc",
        "secret-enc",
        "cookie",
        "set-cookie",
    ]
    .into_iter()
    .map(|k| (k.to_string(), true))
    .collect()
});
