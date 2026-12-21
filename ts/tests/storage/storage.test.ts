import { describe, it, expect, beforeEach, afterEach, vi } from "vitest";
import { fileURLToPath } from "node:url";
import { mkdtempSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { newContext, registryCheck, InSpec, OutSpec, type Specs } from "tangine";
import { DeleteFile, Funcs, PresignURL, UploadFile, isNotFound, newS3Client } from "../../src/storage/index.js";
import { readBody, testServer, thrown } from "../file/helpers.js";

const dir = fileURLToPath(new URL("../../src/storage", import.meta.url));

/** isolateAWSEnv points the AWS SDK at empty config files and fixed test credentials. */
function isolateAWSEnv(): void {
  const d = mkdtempSync(join(tmpdir(), "storage-test-"));
  vi.stubEnv("AWS_CONFIG_FILE", join(d, "config"));
  vi.stubEnv("AWS_SHARED_CREDENTIALS_FILE", join(d, "credentials"));
  vi.stubEnv("AWS_ACCESS_KEY_ID", "AKIDTEST");
  vi.stubEnv("AWS_SECRET_ACCESS_KEY", "secret");
  vi.stubEnv("AWS_SESSION_TOKEN", "");
  vi.stubEnv("AWS_EC2_METADATA_DISABLED", "true");
  vi.stubEnv("AWS_PROFILE", "");
  vi.stubEnv("AWS_REGION", "");
  vi.stubEnv("AWS_DEFAULT_REGION", "");
  vi.stubEnv("AWS_ENDPOINT_URL", "");
  vi.stubEnv("AWS_ENDPOINT_URL_S3", "");
  vi.stubEnv("AWS_MAX_ATTEMPTS", "1");
}

/** badProfile makes client setup fail (Go: AWS_PROFILE=no-such-profile). */
function badProfile(): void {
  vi.stubEnv("AWS_PROFILE", "no-such-profile");
}

beforeEach(isolateAWSEnv);
afterEach(() => { vi.unstubAllEnvs(); });

describe("storage", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("isNotFound", () => {
    const status = (code: number) => Object.assign(new Error("x"), { $metadata: { httpStatusCode: code } });
    const named = (name: string) => Object.assign(new Error(name), { name });
    const coded = (code: string) => Object.assign(new Error("api"), { Code: code });
    for (const err of [named("NoSuchKey"), coded("NoSuchKey"), status(404)]) expect(isNotFound(err)).toBe(true);
    for (const err of [null, new Error("other"), coded("AccessDenied"), status(403)]) expect(isNotFound(err)).toBe(false);
  });

  it("newS3Client", async () => {
    let c = newS3Client("", "ap-northeast-2");
    expect(await c.config.region()).toBe("ap-northeast-2");
    expect(c.config.forcePathStyle).toBeFalsy();
    expect(c.config.endpoint).toBeUndefined();
    c = newS3Client("http://minio:9000", "us-east-1");
    expect(c.config.forcePathStyle).toBe(true);
    const ep = await c.config.endpoint!();
    expect(`${ep.protocol}//${ep.hostname}:${ep.port}`).toBe("http://minio:9000");
    // Go's "missing profile" setup error has no counterpart here: the JS SDK
    // resolves credentials lazily, so the dos below cover it at request time.
  });

  it("DeleteFile", async () => {
    let method = "", path = "";
    const srv = await testServer((req, res) => {
      method = req.method ?? "";
      path = (req.url ?? "").split("?")[0];
      res.statusCode = path === "/bkt/gone" ? 404 : path === "/bkt/denied" ? 403 : 204;
      res.end();
    });
    try {
      const ctx = newContext();
      const bucket = new InSpec({ name: "bucket", value: "bkt" });
      const key = new InSpec({ name: "key", value: "a.txt" });
      const endpoint = new InSpec({ name: "endpoint", value: srv.url });
      const region = new InSpec({ name: "region", value: "us-east-1" });
      const all: Specs = [bucket, key, endpoint, region];
      await DeleteFile(ctx, all);
      expect([method, path]).toEqual(["DELETE", "/bkt/a.txt"]);
      for (const missing of [[key, endpoint, region], [bucket, endpoint, region], [bucket, key, endpoint]]) {
        expect(await thrown(() => DeleteFile(ctx, missing))).toBeInstanceOf(Error);
      }
      expect(await thrown(() => DeleteFile(ctx, [bucket, key, new InSpec({ name: "endpoint", value: 1 }), region]))).toBeInstanceOf(Error);
      await DeleteFile(ctx, [bucket, new InSpec({ name: "key", value: "gone" }), endpoint, region]);
      expect(await thrown(() => DeleteFile(ctx, [bucket, new InSpec({ name: "key", value: "denied" }), endpoint, region]))).toBeInstanceOf(Error);
      badProfile();
      expect(await thrown(() => DeleteFile(ctx, all))).toBeInstanceOf(Error);
    } finally { await srv.close(); }
  });

  it("PresignURL", async () => {
    const ctx = newContext();
    const bucket = new InSpec({ name: "bucket", value: "bkt" });
    const key = new InSpec({ name: "key", value: "a.png" });
    const expires = new InSpec({ name: "expires-in", value: 900 });
    const endpoint = new InSpec({ name: "endpoint", value: "http://minio:9000" });
    const region = new InSpec({ name: "region", value: "us-east-1" });
    const out = new OutSpec({ name: "url", path: ["url"] });
    await PresignURL(ctx, [bucket, key, expires, endpoint, region, out]);
    let v = ctx.get("url") as string;
    expect(v.startsWith("http://minio:9000/bkt/a.png?"), v).toBe(true);
    expect(v).toContain("X-Amz-Expires=900");
    await PresignURL(ctx, [bucket, key, region, out]);
    v = ctx.get("url") as string;
    expect(v.startsWith("https://bkt.s3.us-east-1.amazonaws.com/a.png?"), v).toBe(true);
    expect(v).toContain("X-Amz-Expires=3600");
    for (const missing of [[key, region], [bucket, region], [bucket, key]]) {
      expect(await thrown(() => PresignURL(ctx, missing))).toBeInstanceOf(Error);
    }
    expect(await thrown(() => PresignURL(ctx, [bucket, key, new InSpec({ name: "expires-in", value: "900" }), region]))).toBeInstanceOf(Error);
    expect(await thrown(() => PresignURL(ctx, [bucket, key, new InSpec({ name: "endpoint", value: 1 }), region]))).toBeInstanceOf(Error);
    expect(await thrown(() => PresignURL(ctx, [bucket, key, new InSpec({ name: "region", value: "not a region!" })]))).toBeInstanceOf(Error);
    expect(await thrown(() => PresignURL(ctx, [bucket, key, region, new OutSpec({ name: "url" })]))).toBeInstanceOf(Error);
    badProfile();
    expect(await thrown(() => PresignURL(ctx, [bucket, key, region]))).toBeInstanceOf(Error);
  });

  it("UploadFile", async () => {
    let path = "", ctype = "", body = "";
    const srv = await testServer(async (req, res) => {
      body = await readBody(req);
      path = (req.url ?? "").split("?")[0];
      ctype = String(req.headers["content-type"] ?? "");
      res.statusCode = path === "/bkt/denied" ? 403 : 200;
      res.end();
    });
    try {
      const ctx = newContext();
      const bucket = new InSpec({ name: "bucket", value: "bkt" });
      const key = new InSpec({ name: "key", value: "a/b.png" });
      const data = new InSpec({ name: "data", value: new TextEncoder().encode("PNG") });
      const ctypeIn = new InSpec({ name: "content-type", value: "image/png" });
      const endpoint = new InSpec({ name: "endpoint", value: srv.url });
      const region = new InSpec({ name: "region", value: "us-east-1" });
      const out = new OutSpec({ name: "url", path: ["url"] });
      await UploadFile(ctx, [bucket, key, data, ctypeIn, endpoint, region, out]);
      expect(ctx.get("url")).toBe(srv.url + "/bkt/a/b.png");
      expect([path, ctype]).toEqual(["/bkt/a/b.png", "image/png"]);
      expect(body).toContain("PNG");

      vi.stubEnv("AWS_ENDPOINT_URL_S3", srv.url);
      await UploadFile(ctx, [bucket, key, data, ctypeIn, region, out]);
      expect(ctx.get("url")).toBe("https://bkt.s3.us-east-1.amazonaws.com/a/b.png");
      vi.stubEnv("AWS_ENDPOINT_URL_S3", "");

      const all: Specs = [bucket, key, data, ctypeIn, endpoint, region];
      for (let i = 0; i < all.length; i++) {
        if (i === 4) continue;
        const missing = [...all.slice(0, i), ...all.slice(i + 1)];
        expect(await thrown(() => UploadFile(ctx, missing)), `missing input ${i}`).toBeInstanceOf(Error);
      }
      expect(await thrown(() => UploadFile(ctx, [bucket, key, data, ctypeIn, new InSpec({ name: "endpoint", value: 1 }), region]))).toBeInstanceOf(Error);
      expect(await thrown(() => UploadFile(ctx, [bucket, new InSpec({ name: "key", value: "denied" }), data, ctypeIn, endpoint, region]))).toBeInstanceOf(Error);
      expect(await thrown(() => UploadFile(ctx, [bucket, key, data, ctypeIn, endpoint, region, new OutSpec({ name: "url" })]))).toBeInstanceOf(Error);
      badProfile();
      expect(await thrown(() => UploadFile(ctx, all))).toBeInstanceOf(Error);
    } finally { await srv.close(); }
  });
});
