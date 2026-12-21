import { DeleteObjectCommand, GetObjectCommand, PutObjectCommand } from "@aws-sdk/client-s3";
import { getSignedUrl } from "@aws-sdk/s3-request-presigner";
import { arg, FuncKind, optArg, specsSet, type Context, type Registry, type Specs } from "tangine";
import { tBytes, tInt64, tString } from "../internal/check.js";
import { isNotFound } from "./is-not-found.js";
import { newS3Client } from "./new-s3-client.js";

export { isNotFound } from "./is-not-found.js";
export { newS3Client } from "./new-s3-client.js";

/**
 * UploadFile is the object-upload do (@func uploadFile): it puts data with
 * content-type under bucket/key and writes the object URL to the "url"
 * output — https://<bucket>.s3.<region>.amazonaws.com/<key>, or
 * <endpoint>/<bucket>/<key> when endpoint (optional; MinIO etc.) is given.
 * A missing input, client setup failure or PutObject failure is thrown.
 */
export async function UploadFile(ctx: Context, specs: Specs): Promise<void> {
  const bucket = arg(ctx, specs, "bucket", tString);
  const key = arg(ctx, specs, "key", tString);
  const data = arg(ctx, specs, "data", tBytes);
  const contentType = arg(ctx, specs, "content-type", tString);
  const endpoint = optArg(ctx, specs, "endpoint", tString) ?? "";
  const region = arg(ctx, specs, "region", tString);
  const client = newS3Client(endpoint, region);
  await client.send(new PutObjectCommand({ Bucket: bucket, Key: key, Body: data, ContentType: contentType }));
  let url = `https://${bucket}.s3.${region}.amazonaws.com/${key}`;
  if (endpoint !== "") url = `${endpoint}/${bucket}/${key}`;
  specsSet(specs, ctx, "url", url);
}

/**
 * DeleteFile is the object-delete do (@func deleteFile): it deletes
 * bucket/key, using endpoint (optional; MinIO etc.) when given. A missing
 * input, client setup failure or DeleteObject failure is thrown; a key that
 * is already missing (NoSuchKey or 404) is success, so deleting is
 * idempotent.
 */
export async function DeleteFile(ctx: Context, specs: Specs): Promise<void> {
  const bucket = arg(ctx, specs, "bucket", tString);
  const key = arg(ctx, specs, "key", tString);
  const endpoint = optArg(ctx, specs, "endpoint", tString) ?? "";
  const region = arg(ctx, specs, "region", tString);
  const client = newS3Client(endpoint, region);
  try {
    await client.send(new DeleteObjectCommand({ Bucket: bucket, Key: key }));
  } catch (e) {
    if (isNotFound(e)) return;
    throw e;
  }
}

/**
 * PresignURL is the presign do (@func presignURL): it signs a GET for
 * bucket/key valid for expires-in seconds (optional; <= 0 or absent means
 * 3600) and writes it to the "url" output. endpoint is optional (MinIO etc.).
 * A missing input, client setup failure or signing failure is thrown.
 */
export async function PresignURL(ctx: Context, specs: Specs): Promise<void> {
  const bucket = arg(ctx, specs, "bucket", tString);
  const key = arg(ctx, specs, "key", tString);
  let expiresIn = optArg(ctx, specs, "expires-in", tInt64) ?? 0;
  const endpoint = optArg(ctx, specs, "endpoint", tString) ?? "";
  const region = arg(ctx, specs, "region", tString);
  const client = newS3Client(endpoint, region);
  if (expiresIn <= 0) expiresIn = 3600;
  const url = await getSignedUrl(client, new GetObjectCommand({ Bucket: bucket, Key: key }), { expiresIn });
  specsSet(specs, ctx, "url", url);
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  UploadFile: { fn: UploadFile, kind: FuncKind.Do, usage: `
in:
  bucket: string
  key: string
  data: "[]byte"
  content-type: string
  endpoint: string
  region: string
out:
  url: string
` },
  DeleteFile: { fn: DeleteFile, kind: FuncKind.Do, usage: `
in:
  bucket: string
  key: string
  endpoint: string
  region: string
` },
  PresignURL: { fn: PresignURL, kind: FuncKind.Do, usage: `
in:
  bucket: string
  key: string
  expires-in: int64
  endpoint: string
  region: string
out:
  url: string
` },
};
