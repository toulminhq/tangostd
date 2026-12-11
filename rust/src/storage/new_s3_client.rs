use std::env;
use std::error::Error;
use std::net::IpAddr;

use s3::creds::Credentials;
use s3::{Bucket, Region};

/// region의 bucket을 가리키는 rust-s3 버킷을 만든다(Go `newS3Client`). 비지 않은
/// endpoint(MinIO, LocalStack, R2 등)는 그 주소에 path style로 보낸다. endpoint가 비면
/// `AWS_ENDPOINT_URL_S3`·`AWS_ENDPOINT_URL` 환경 변수를(호스트가 IP면 path style),
/// 그것도 없으면 `https://s3.<region>.amazonaws.com`에 virtual-host style로 보낸다.
///
/// 자격 증명(Go `config.LoadDefaultConfig`의 기본 체인 대신): `AWS_PROFILE`이 있으면 그
/// 프로필이 공유 자격 증명 파일에 있어야 한다(없으면 오류). 그다음 `AWS_ACCESS_KEY_ID`·
/// `AWS_SECRET_ACCESS_KEY`(·`AWS_SESSION_TOKEN`) 환경 변수, 그다음 프로필 자격 증명이다.
/// 어느 것도 없으면 Go는 요청 때 실패하지만 여기서는 바로 오류다. EC2·ECS 메타데이터는
/// 보지 않는다.
pub(super) fn new_s3_client(
    bucket: &str,
    endpoint: &str,
    region: &str,
) -> Result<Box<Bucket>, Box<dyn Error>> {
    let creds = credentials()?;
    let (url, path_style) = if !endpoint.is_empty() {
        (endpoint.to_string(), true)
    } else if let Some(url) = env_endpoint() {
        let ip = is_ip_host(&url);
        (url, ip)
    } else {
        (format!("https://s3.{region}.amazonaws.com"), false)
    };
    let b = Bucket::new(
        bucket,
        Region::Custom {
            region: region.into(),
            endpoint: url,
        },
        creds,
    )?;
    Ok(if path_style { b.with_path_style() } else { b })
}

fn env_nonempty(name: &str) -> Option<String> {
    env::var(name).ok().filter(|v| !v.is_empty())
}

fn credentials() -> Result<Credentials, Box<dyn Error>> {
    let profile = match env_nonempty("AWS_PROFILE") {
        Some(p) => Some(Credentials::from_profile(Some(&p))?),
        None => None,
    };
    if let (Some(ak), Some(sk)) = (
        env_nonempty("AWS_ACCESS_KEY_ID"),
        env_nonempty("AWS_SECRET_ACCESS_KEY"),
    ) {
        let token = env_nonempty("AWS_SESSION_TOKEN");
        return Ok(Credentials::new(
            Some(&ak),
            Some(&sk),
            None,
            token.as_deref(),
            None,
        )?);
    }
    match profile {
        Some(c) => Ok(c),
        None => Ok(Credentials::from_profile(None)?),
    }
}

fn env_endpoint() -> Option<String> {
    env_nonempty("AWS_ENDPOINT_URL_S3").or_else(|| env_nonempty("AWS_ENDPOINT_URL"))
}

/// endpoint의 호스트가 IP 주소인지.
fn is_ip_host(url: &str) -> bool {
    let rest = url.split_once("://").map_or(url, |(_, r)| r);
    let host = rest.split('/').next().unwrap_or_default();
    if let Some(v6) = host.strip_prefix('[') {
        return v6
            .split(']')
            .next()
            .is_some_and(|h| h.parse::<IpAddr>().is_ok());
    }
    host.rsplit_once(':')
        .map_or(host, |(h, _)| h)
        .parse::<IpAddr>()
        .is_ok()
}
