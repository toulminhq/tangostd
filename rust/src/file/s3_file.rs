use std::error::Error;
use std::io::{self, Cursor, Read};

use s3::Bucket;

use super::is_not_found::is_not_found;
use super::FileModel;

/// S3 FileModel(Go `s3File`). 오류는 rust-s3의 `S3Error` 그대로다.
pub(super) struct S3File {
    pub(super) bucket: Box<Bucket>,
}

impl FileModel for S3File {
    /// body를 다 읽어 PutObject로 올린다(Go `s3File.Upload`는 흘려 보낸다).
    fn upload(&self, key: &str, body: &mut dyn Read) -> Result<(), Box<dyn Error>> {
        let mut data = Vec::new();
        body.read_to_end(&mut data)?;
        self.bucket.put_object(key, &data)?;
        Ok(())
    }

    /// GetObject의 본문(Go `s3File.Download`). rust-s3는 본문을 다 받아 오고, 연결이 일찍
    /// 끊겨 Content-Length보다 짧으면 그대로 돌려주므로 여기서 길이를 맞춰 보고
    /// `UnexpectedEof` 오류로 바꾼다(Go는 본문을 읽을 때 `io.ErrUnexpectedEOF`).
    fn download(&self, key: &str) -> Result<Box<dyn Read>, Box<dyn Error>> {
        let res = self.bucket.get_object(key)?;
        let body = res.bytes().to_vec();
        let want = res
            .headers()
            .get("content-length")
            .and_then(|v| v.parse::<usize>().ok());
        if want.is_some_and(|n| n != body.len()) {
            return Err(Box::new(io::Error::new(
                io::ErrorKind::UnexpectedEof,
                "unexpected EOF",
            )));
        }
        Ok(Box::new(Cursor::new(body)))
    }

    /// DeleteObject(Go `s3File.Delete`). 없는 key(NoSuchKey나 404)는 오류가 아니다.
    fn delete(&self, key: &str) -> Result<(), Box<dyn Error>> {
        match self.bucket.delete_object(key) {
            Ok(_) => Ok(()),
            Err(e) => {
                let e: Box<dyn Error> = Box::new(e);
                if is_not_found(e.as_ref()) {
                    Ok(())
                } else {
                    Err(e)
                }
            }
        }
    }
}
