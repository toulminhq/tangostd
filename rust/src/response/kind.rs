/// 워크플로가 무엇으로 답하는지(Go `Kind`). 마지막에 부른 응답 종류 do가 이긴다.
/// [`Kind::Unset`](Go 빈 Kind "")은 종류 do가 돌지 않았다는 뜻이다(Header/Cookie만, 또는 아무것도).
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum Kind {
    /// 종류 do가 돌지 않았다(Go `""`).
    #[default]
    Unset,
    /// Body를 JSON으로 답한다(`json`, `json_status`; Go `KindJSON`).
    Json,
    /// 본문 없는 204로 답한다(`no_content`; Go `KindNoContent`).
    NoContent,
    /// Status와 Location 헤더로 답한다(`redirect`; Go `KindRedirect`).
    Redirect,
    /// File을 내려받기나 바로 보기로 답한다(`file`; Go `KindFile`).
    File,
}
