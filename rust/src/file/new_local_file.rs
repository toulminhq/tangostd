use std::sync::Arc;

use super::local_file::LocalFile;
use super::FileModel;

/// 로컬 파일 시스템의 root 아래에 저장하는 FileModel을 만든다(Go `NewLocalFile`).
pub fn new_local_file(root: &str) -> Arc<dyn FileModel> {
    Arc::new(LocalFile { root: root.into() })
}
