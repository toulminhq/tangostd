use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, opt_arg, Context, Spec};

use super::is_not_found::is_not_found;
use super::new_s3_client::new_s3_client;

/// 객체 지우기 do(Go `DeleteFile`): bucket/key를 지운다. endpoint(선택; MinIO 등)를 주면 그곳에
/// 보낸다. 입력이 없거나 클라이언트 설정이나 DeleteObject가 실패하면 오류이고, 이미 없는
/// key(NoSuchKey나 404)는 성공이다(지우기는 멱등; 어느 쪽이든 HTTP 204).
pub fn delete_file(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let bucket: String = arg(ctx, specs, "bucket")?;
    let key: String = arg(ctx, specs, "key")?;
    let endpoint: String = opt_arg(ctx, specs, "endpoint")?;
    let region: String = arg(ctx, specs, "region")?;
    let client = new_s3_client(&bucket, &endpoint, &region)?;
    match client.delete_object(&key) {
        Ok(_) => Ok(()),
        Err(e) if is_not_found(&e) => Ok(()),
        Err(e) => Err(Box::new(e)),
    }
}
