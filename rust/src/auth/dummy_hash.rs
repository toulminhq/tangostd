/// 없는 계정 경로에서도 bcrypt 비용을 치르게 하려고 미리 계산한 해시(Go `DummyHash`,
/// cost 10). 어떤 실제 비밀번호와도 맞지 않는다. 비용을 바꾸지 않는다.
pub const DUMMY_HASH: &str = "$2a$10$N9qo8uLOickgx2ZMRZoMyeIjZAgcfl7p92ldGxad68LJZdL17lhWy";
