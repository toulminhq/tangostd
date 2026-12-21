from __future__ import annotations

from typing import Any

import boto3
from botocore.config import Config


def _new_s3_client(endpoint: str, region: str) -> Any:
    """기본 자격 증명 사슬(환경 변수, 공유 설정, 프로필 등)로 S3 클라이언트를 만든다.
    endpoint가 있으면(MinIO, LocalStack, R2 …) 그 주소를 경로 방식으로 쓴다.
    서명은 Go aws-sdk-go-v2처럼 SigV4다."""
    session = boto3.session.Session(region_name=region)
    s3cfg: dict[str, Any] = {"addressing_style": "path"} if endpoint else {}
    return session.client("s3", endpoint_url=endpoint or None,
                          config=Config(signature_version="s3v4", s3=s3cfg))
