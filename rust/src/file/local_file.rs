use std::error::Error;
use std::fs;
use std::io::{self, Read};

use super::is_not_found::is_not_found;
use super::open_local_root::{confine, open_local_root};
use super::FileModel;

/// 로컬 파일 시스템 FileModel(Go `localFile`). 모든 key는 root 안으로 묶인다.
pub(super) struct LocalFile {
    pub(super) root: String,
}

impl FileModel for LocalFile {
    /// body를 root/key에 쓰고 root와 key의 부모 폴더를 만든다(Go `localFile.Upload`).
    /// 절대 경로이거나 root 밖으로 나가는("..") key는 400 오류이고, root 밖으로 나가는
    /// 심볼릭 링크도 오류다.
    fn upload(&self, key: &str, body: &mut dyn Read) -> Result<(), Box<dyn Error>> {
        let (root, name) = open_local_root(&self.root, key, true)?;
        let path = confine(&root, &name, true)?;
        if let Some(parent) = path.parent() {
            fs::create_dir_all(parent)?;
        }
        // 폴더를 만드는 사이 새 경로가 생겼으니 한 번 더 본다.
        let path = confine(&root, &name, true)?;
        let mut out = fs::File::create(path)?;
        io::copy(body, &mut out)?;
        Ok(())
    }

    /// root/key를 연다(Go `localFile.Download`). 절대 경로이거나 root 밖으로 나가는 key는
    /// 400 오류이고, root 밖으로 나가는 심볼릭 링크도 오류다.
    fn download(&self, key: &str) -> Result<Box<dyn Read>, Box<dyn Error>> {
        let (root, name) = open_local_root(&self.root, key, false)?;
        let path = confine(&root, &name, true)?;
        Ok(Box::new(fs::File::open(path)?))
    }

    /// root/key를 지운다(Go `localFile.Delete`; 파일이나 빈 폴더). 없는 파일(또는 root)은
    /// 오류가 아니다. 절대 경로이거나 root 밖으로 나가는 key는 400 오류다.
    fn delete(&self, key: &str) -> Result<(), Box<dyn Error>> {
        let res = open_local_root(&self.root, key, false).and_then(|(root, name)| {
            let path = confine(&root, &name, false)?;
            let meta = fs::symlink_metadata(&path)?;
            if meta.is_dir() {
                fs::remove_dir(&path)?;
            } else {
                fs::remove_file(&path)?;
            }
            Ok(())
        });
        match res {
            Err(e) if is_not_found(e.as_ref()) => Ok(()),
            other => other,
        }
    }
}
