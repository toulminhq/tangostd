use std::fmt;

/// 모더레이션 판정 액션(Go `Action`). 문자열 값은 `Display`로 낸다(`"allow"`·`"flag"`·`"block"`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Action {
    /// verdict > 0.3 (Go `ActionAllow`).
    Allow,
    /// 0 < verdict <= 0.3 (Go `ActionFlag`).
    Flag,
    /// verdict <= 0 (Go `ActionBlock`).
    Block,
}

impl fmt::Display for Action {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Action::Allow => "allow",
            Action::Flag => "flag",
            Action::Block => "block",
        })
    }
}
