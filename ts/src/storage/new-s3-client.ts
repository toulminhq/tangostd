import { S3Client, type S3ClientConfig } from "@aws-sdk/client-s3";

/**
 * newS3Client builds an S3 client for region from the default AWS
 * configuration (environment, shared config files, IMDS). A non-empty
 * endpoint (MinIO, LocalStack, R2, ...) becomes the endpoint with path-style
 * addressing. Unlike Go's config.LoadDefaultConfig, the JS SDK resolves
 * credentials lazily: a configuration error surfaces on the first request.
 */
export function newS3Client(endpoint: string, region: string): S3Client {
  const cfg: S3ClientConfig = { region };
  if (endpoint !== "") {
    cfg.endpoint = endpoint;
    cfg.forcePathStyle = true;
  }
  return new S3Client(cfg);
}
