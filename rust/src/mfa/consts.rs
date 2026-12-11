//! TOTP 매개변수(RFC 6238: SHA-1, 6자리, 30초 칸), 저장 비밀 꼴의 머리말, 한 벌의 백업 코드
//! 수(Go `consts.go`).

pub(super) const TOTP_DIGITS: usize = 6;
pub(super) const TOTP_PERIOD: i64 = 30;
pub(super) const ENC_PREFIX: &str = "v1:";
pub(super) const BACKUP_CODE_COUNT: usize = 10;
