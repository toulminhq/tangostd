use std::any::Any;
use std::error::Error;
use std::io::Read;

/// 파일·객체 저장소(Go `FileModel`). Go 메서드의 `context.Context`는 없다(동기 호출).
pub trait FileModel: Any + Send + Sync {
    /// body를 key에 쓴다.
    fn upload(&self, key: &str, body: &mut dyn Read) -> Result<(), Box<dyn Error>>;
    /// key의 내용을 읽을 reader(Go `io.ReadCloser`; 닫기는 drop).
    fn download(&self, key: &str) -> Result<Box<dyn Read>, Box<dyn Error>>;
    /// key를 지운다.
    fn delete(&self, key: &str) -> Result<(), Box<dyn Error>>;
}
