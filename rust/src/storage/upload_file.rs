use std::error::Error;
use std::rc::Rc;

use tangine::{arg, opt_arg, specs_set, Context, Spec};

use super::new_s3_client::new_s3_client;

/// 객체 올리기 do(Go `UploadFile`): data를 content-type으로 bucket/key에 넣고 객체 URL을 "url"
/// 출력에 쓴다. URL은 `https://<bucket>.s3.<region>.amazonaws.com/<key>`이고, endpoint(선택;
/// MinIO 등)를 주면 `<endpoint>/<bucket>/<key>`다. 입력이 없거나 클라이언트 설정이나
/// PutObject가 실패하면 오류다.
pub fn upload_file(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let bucket: String = arg(ctx, specs, "bucket")?;
    let key: String = arg(ctx, specs, "key")?;
    let data: Vec<u8> = arg(ctx, specs, "data")?;
    let content_type: String = arg(ctx, specs, "content-type")?;
    let endpoint: String = opt_arg(ctx, specs, "endpoint")?;
    let region: String = arg(ctx, specs, "region")?;
    let client = new_s3_client(&bucket, &endpoint, &region)?;
    client.put_object_with_content_type(&key, &data, &content_type)?;
    let url = if endpoint.is_empty() {
        format!("https://{bucket}.s3.{region}.amazonaws.com/{key}")
    } else {
        format!("{endpoint}/{bucket}/{key}")
    };
    specs_set(ctx, specs, "url", Rc::new(url))
}
