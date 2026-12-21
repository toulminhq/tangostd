/// tangdown의 `eval.compareIn`(Go `inCommaList`): `rhs`를 쉼표로 나눠 공백을 다듬은 항목 중 하나가
/// `lhs`와 같으면 속한다. 빈 항목은 건너뛰어 ""는 ""나 "a,,b"에 속하지 않는다.
pub(super) fn in_comma_list(lhs: &str, rhs: &str) -> bool {
    rhs.split(',').any(|item| {
        let item = item.trim();
        !item.is_empty() && item == lhs
    })
}
