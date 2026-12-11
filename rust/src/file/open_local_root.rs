use std::error::Error;
use std::fs;
use std::io;
use std::path::{Path, PathBuf};

use crate::errors;

/// key가 root 안의 경로인지 보고(Go `filepath.IsLocal`: 비지 않고, 절대 경로가 아니고, ".."로
/// 밖으로 나가지 않는다; 아니면 400 `ServiceError`) root를 연다(Go `openLocalRoot`).
/// create면 root를 먼저 만든다(Upload). 아니면 없는 root는 `NotFound` `io::Error`다.
/// root(정규화한 절대 경로)와 ".", ".."를 풀어 낸 key를 돌려준다.
///
/// Go는 `os.Root`로 열어 root 안의 심볼릭 링크가 밖으로 나가지 못하게 한다. Rust 표준
/// 라이브러리에는 그것이 없어 [`confine`]이 경로의 링크를 하나씩 풀어 본다.
pub(super) fn open_local_root(
    root: &str,
    key: &str,
    create: bool,
) -> Result<(PathBuf, PathBuf), Box<dyn Error>> {
    let Some(name) = local_name(key) else {
        return Err(Box::new(errors::new(
            400,
            "bad_request",
            "invalid file key",
        )));
    };
    if create {
        fs::create_dir_all(root)?;
    }
    let meta = fs::metadata(root)?;
    if !meta.is_dir() {
        return Err(Box::new(io::Error::other(format!(
            "openat {root}: not a directory"
        ))));
    }
    Ok((fs::canonicalize(root)?, name))
}

/// key가 local이면 ".", ".."를 풀어 낸 상대 경로, 아니면 `None`(Go `filepath.IsLocal`).
fn local_name(key: &str) -> Option<PathBuf> {
    if key.is_empty() || Path::new(key).is_absolute() {
        return None;
    }
    let mut parts: Vec<&str> = Vec::new();
    for part in key.split('/') {
        match part {
            "" | "." => {}
            ".." => {
                parts.pop()?;
            }
            p => parts.push(p),
        }
    }
    Some(parts.iter().collect())
}

/// root/name의 앞 경로들(follow_last면 마지막까지)에 있는 심볼릭 링크를 풀어 root 밖을
/// 가리키면 오류다. 아직 없는 경로부터는 보지 않는다. root/name을 돌려준다.
/// 보고 나서 여는 사이에 링크가 바뀌는 경쟁은 막지 못한다(Go `os.Root`는 막는다).
pub(super) fn confine(
    root: &Path,
    name: &Path,
    follow_last: bool,
) -> Result<PathBuf, Box<dyn Error>> {
    let parts: Vec<_> = name.components().collect();
    let mut cur = root.to_path_buf();
    for (i, part) in parts.iter().enumerate() {
        cur.push(part);
        if i + 1 == parts.len() && !follow_last {
            break;
        }
        match fs::symlink_metadata(&cur) {
            Err(e) if e.kind() == io::ErrorKind::NotFound => break,
            Err(e) => return Err(Box::new(e)),
            Ok(m) if m.file_type().is_symlink() => {
                if !fs::canonicalize(&cur)?.starts_with(root) {
                    return Err(Box::new(io::Error::other(format!(
                        "openat {}: path escapes from parent",
                        name.display()
                    ))));
                }
            }
            Ok(_) => {}
        }
    }
    Ok(root.join(name))
}
