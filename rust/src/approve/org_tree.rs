/// 조직 위계 조회(Go `OrgTree`). ctx와 입력에는 `Rc<dyn OrgTree>`로 넣는다.
pub trait OrgTree {
    /// `approver_id`가 `requester_id`의 직속 상사인지.
    fn is_direct_manager(&self, approver_id: &str, requester_id: &str) -> bool;
    /// 사용자의 직급.
    fn level(&self, user_id: &str) -> i64;
}
