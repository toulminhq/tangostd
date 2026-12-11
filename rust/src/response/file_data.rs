/// [`Kind::File`](super::Kind::File) 응답이 보내는 파일(Go `FileData`). `path`(호스트가 내보내는
/// 로컬 파일)와 `content`(바이트, 예: file 다운로드 본문) 중 정확히 하나가 차 있다. `filename`은
/// 내려받을 이름(기본: `path`의 끝 이름), `content_type`은 미디어 형(기본: `filename` 확장자로,
/// 없으면 application/octet-stream), `disposition`은 "attachment"(기본)나 "inline"이다.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct FileData {
    pub path: String,
    pub content: Vec<u8>,
    pub filename: String,
    pub content_type: String,
    pub disposition: String,
}
