/// 앞뒤 공백을 자르고 `-`, ` `, `\t`를 지우고 소문자로 바꾼다(Go `normalizeBackupCode`).
pub(super) fn normalize_backup_code(code: &str) -> String {
    code.trim()
        .chars()
        .filter(|c| !matches!(c, '-' | ' ' | '\t'))
        .collect::<String>()
        .to_lowercase()
}
