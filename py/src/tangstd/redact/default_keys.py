# DEFAULT_KEYS: replace_attr가 쓰는 민감한 속성 키의 기본 목록(Go DefaultKeys).
# 생성된 로거 초기화가 이것을 복사해 DDL `-- @sensitive` 열 이름을 더한다.
# 키는 모두 소문자다. snake_case와, TANGDOWN가 그렇게 부르는 것은 kebab-case로도 적는다.
DEFAULT_KEYS: dict[str, bool] = {
    "password": True,
    "password_hash": True,
    "passwordhash": True,
    "secret": True,
    "token": True,
    "access_token": True,
    "refresh_token": True,
    "api_key": True,
    "apikey": True,
    "ssn": True,
    "credit_card": True,
    "cvv": True,
    "authorization": True,
    # TANGDOWN 입력·출력 이름은 kebab-case다.
    "password-hash": True,
    "access-token": True,
    "refresh-token": True,
    "api-key": True,
    "credit-card": True,
    "id_token": True,
    "id-token": True,
    "client_secret": True,
    "client-secret": True,
    "private_key": True,
    "private-key": True,
    "secret_enc": True,
    "secret-enc": True,
    "cookie": True,
    "set-cookie": True,
}
