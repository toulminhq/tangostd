/// 예산 상태(Go `Budget`). ctx와 입력에는 `Budget` 값 그대로 넣는다(Go `*Budget`;
/// nil 포인터는 nil `()`).
#[derive(Debug, Clone, Default, PartialEq)]
pub struct Budget {
    pub remaining: f64,
    pub frozen: bool,
}
