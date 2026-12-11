use std::error::Error;
use std::rc::Rc;

use toulmin::{arg, opt_arg, specs_set, Context, Spec};

use super::new_s3_client::new_s3_client;

/// 서명 URL do(Go `PresignURL`): bucket/key의 GET을 expires-in초(선택; 0 이하나 없으면 3600)
/// 동안 쓸 수 있게 서명해 "url" 출력에 쓴다. endpoint는 선택(MinIO 등). 입력이 없거나
/// 클라이언트 설정이나 서명이 실패하면 오류다. rust-s3는 7일(604800초)을 넘는 expires-in을
/// 오류로 돌려준다.
pub fn presign_url(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let bucket: String = arg(ctx, specs, "bucket")?;
    let key: String = arg(ctx, specs, "key")?;
    let mut expires_in: i64 = opt_arg(ctx, specs, "expires-in")?;
    let endpoint: String = opt_arg(ctx, specs, "endpoint")?;
    let region: String = arg(ctx, specs, "region")?;
    let client = new_s3_client(&bucket, &endpoint, &region)?;
    if expires_in <= 0 {
        expires_in = 3600;
    }
    let expiry = u32::try_from(expires_in)
        .map_err(|_| format!("storage: expires-in {expires_in} out of range"))?;
    let url = client.presign_get(&key, expiry, None)?;
    specs_set(ctx, specs, "url", Rc::new(url))
}
