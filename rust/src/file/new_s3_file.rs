use std::sync::Arc;

use s3::Bucket;

use super::s3_file::S3File;
use super::FileModel;

/// S3 버킷에 저장하는 FileModel을 만든다(Go `NewS3File(client, bucket)`). rust-s3의
/// [`Bucket`]은 Go `*s3.Client`(접속·자격 증명·리전·path style)와 버킷 이름을 함께 담으므로
/// 인자가 하나다.
pub fn new_s3_file(bucket: Box<Bucket>) -> Arc<dyn FileModel> {
    Arc::new(S3File { bucket })
}
