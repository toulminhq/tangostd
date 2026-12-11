import { DeleteObjectCommand, GetObjectCommand, PutObjectCommand, type S3Client } from "@aws-sdk/client-s3";
import type { FileModel } from "./file-model.js";
import { isNotFound } from "./not-found.js";

/** S3File is a FileModel backed by an S3 bucket. */
export class S3File implements FileModel {
  readonly client: S3Client;
  readonly bucket: string;

  constructor(client: S3Client, bucket: string) {
    this.client = client;
    this.bucket = bucket;
  }

  /** upload PUTs body under key. */
  async upload(key: string, body: string | Uint8Array): Promise<void> {
    await this.client.send(new PutObjectCommand({ Bucket: this.bucket, Key: key, Body: body }));
  }

  /** download GETs key and reads the whole body; a short body is an error. */
  async download(key: string): Promise<Uint8Array> {
    const out = await this.client.send(new GetObjectCommand({ Bucket: this.bucket, Key: key }));
    if (!out.Body) return new Uint8Array();
    return await out.Body.transformToByteArray();
  }

  /**
   * delete removes key from the bucket. A missing key (NoSuchKey or a 404
   * response) is not an error: deleting is idempotent.
   */
  async delete(key: string): Promise<void> {
    try {
      await this.client.send(new DeleteObjectCommand({ Bucket: this.bucket, Key: key }));
    } catch (e) {
      if (isNotFound(e)) return;
      throw e;
    }
  }
}

/** newS3File creates a FileModel backed by AWS S3. */
export function newS3File(client: S3Client, bucket: string): FileModel {
  return new S3File(client, bucket);
}
