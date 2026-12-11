/// 리소스 종류와 그 소유자 열의 매핑. 검증기·코드 생성기가 [`ownerships`](super::ownerships)로
/// 읽는 메타 표다. `check`는 이것으로 DB를 조회하지 않는다.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct OwnershipMapping {
    pub resource: String,
    pub table: String,
    pub column: String,
}
