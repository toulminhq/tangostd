/// `p`를 "/"와 "\"로 나눈 요소 중 ".."가 있는지. 요청 데이터로 지은 File 경로("uploads/" + 이름)가
/// "../"로 제 폴더를 벗어나면 안 된다.
pub(super) fn has_dot_dot(p: &str) -> bool {
    p.split(['/', '\\']).any(|el| el == "..")
}
