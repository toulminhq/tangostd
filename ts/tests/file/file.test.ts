import { describe, it, expect, afterEach } from "vitest";
import { fileURLToPath } from "node:url";
import { mkdtempSync, mkdirSync, readFileSync, statSync, symlinkSync, writeFileSync, existsSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { newContext, registryCheck, InSpec, OutSpec } from "tangine";
import { ServiceError } from "../../src/errors/index.js";
import {
  Delete, Download, Funcs, LocalFile, S3File, Upload, init, isNotFound, newLocalFile, newS3File, openLocalRoot,
  requireModel, wrapNotFound,
} from "../../src/file/index.js";
import { newTestS3Client, readBody, testServer, thrown } from "./helpers.js";

const dir = fileURLToPath(new URL("../../src/file", import.meta.url));
const tempDir = () => mkdtempSync(join(tmpdir(), "file-test-"));
const enoent = () => Object.assign(new Error("no such file"), { code: "ENOENT" });
const is400 = (e: unknown) => e instanceof ServiceError && e.status === 400;
const is404 = (e: unknown) => e instanceof ServiceError && e.status === 404;

afterEach(() => init(null));

describe("file", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("Init", () => {
    const m = newLocalFile(tempDir());
    init(m);
    expect(requireModel()).toBe(m);
  });

  it("Delete", async () => {
    const root = tempDir();
    const path = join(root, "a.txt");
    writeFileSync(path, "x");
    init(newLocalFile(root));
    const ctx = newContext();
    const key = [new InSpec({ name: "key", value: "a.txt" })];
    await Delete(ctx, key);
    expect(existsSync(path)).toBe(false);
    expect(await thrown(() => Delete(ctx, []))).toBeInstanceOf(Error);
    await Delete(ctx, key); // already missing is success
    init(null);
    expect(await thrown(() => Delete(ctx, key))).toBeInstanceOf(Error);
  });

  it("Download", async () => {
    const root = tempDir();
    writeFileSync(join(root, "a.txt"), "hello");
    init(newLocalFile(root));
    const ctx = newContext();
    const key = new InSpec({ name: "key", value: "a.txt" });
    await Download(ctx, [key, new OutSpec({ name: "body", path: ["content"] })]);
    expect(ctx.get("content")).toBe("hello");
    expect(await thrown(() => Download(ctx, []))).toBeInstanceOf(Error);
    const missing = [new InSpec({ name: "key", value: "missing.txt" })];
    expect(is404(await thrown(() => Download(ctx, missing)))).toBe(true);
    expect(await thrown(() => Download(ctx, [key, new OutSpec({ name: "body" })]))).toBeInstanceOf(Error);

    const short = await testServer((_req, res) => {
      res.setHeader("Content-Length", "100");
      res.write("abc", () => res.socket?.destroy());
    });
    try {
      init(newS3File(newTestS3Client(short.url), "bkt"));
      const err = await thrown(() => Download(ctx, [key]));
      expect(err).toBeInstanceOf(Error);
      expect(err).not.toBeInstanceOf(ServiceError);
    } finally { await short.close(); }

    const notFound = await testServer((_req, res) => { res.statusCode = 404; res.end("404 page not found\n"); });
    try {
      init(newS3File(newTestS3Client(notFound.url), "bkt"));
      expect(is404(await thrown(() => Download(ctx, missing)))).toBe(true);
    } finally { await notFound.close(); }

    init(null);
    expect(await thrown(() => Download(ctx, [key]))).toBeInstanceOf(Error);
  });

  it("isNotFound", async () => {
    const srv = await testServer((req, res) => { res.statusCode = (req.url ?? "").split("?")[0] === "/bkt/gone" ? 404 : 403; res.end(); });
    try {
      const f = newS3File(newTestS3Client(srv.url), "bkt");
      const s3Err = (key: string) => thrown(() => f.download(key));
      const noSuchKey = Object.assign(new Error("NoSuchKey"), { name: "NoSuchKey" });
      const coded = Object.assign(new Error("api"), { Code: "NoSuchKey" });
      for (const err of [new Error("x", { cause: enoent() }), noSuchKey, coded, await s3Err("gone")]) {
        expect(isNotFound(err), String(err)).toBe(true);
      }
      const denied = Object.assign(new Error("api"), { Code: "AccessDenied" });
      for (const err of [null, new Error("other"), denied, await s3Err("denied")]) {
        expect(isNotFound(err), String(err)).toBe(false);
      }
    } finally { await srv.close(); }
  });

  it("LocalFile.delete", async () => {
    const root = tempDir();
    const path = join(root, "a.txt");
    writeFileSync(path, "x");
    const f = newLocalFile(root);
    await f.delete("a.txt");
    expect(existsSync(path)).toBe(false);
    await f.delete("a.txt");
    mkdirSync(join(root, "dir"));
    writeFileSync(join(root, "dir", "b"), "x");
    expect(await thrown(() => f.delete("dir"))).toBeInstanceOf(Error);
  });

  it("LocalFile.download", async () => {
    const root = tempDir();
    writeFileSync(join(root, "a.txt"), "hello");
    const f = newLocalFile(root);
    expect(new TextDecoder().decode(await f.download("a.txt"))).toBe("hello");
    expect(await thrown(() => f.download("missing.txt"))).toBeInstanceOf(Error);
    expect(await thrown(() => f.download("../a.txt"))).toBeInstanceOf(Error);
  });

  it("LocalFile escape", async () => {
    const base = tempDir();
    const root = join(base, "root");
    const outside = join(base, "secret.txt");
    writeFileSync(outside, "secret");
    const f = newLocalFile(root);
    for (const key of ["../secret.txt", "a/../../secret.txt", outside, ""]) {
      expect(is400(await thrown(() => f.upload(key, "pwned"))), `upload ${key}`).toBe(true);
      expect(is400(await thrown(() => f.download(key))), `download ${key}`).toBe(true);
      expect(is400(await thrown(() => f.delete(key))), `delete ${key}`).toBe(true);
    }
    expect(readFileSync(outside, "utf8")).toBe("secret");
    await f.upload("in/a.txt", "ok");
    symlinkSync(base, join(root, "link"));
    expect(await thrown(() => f.download("link/secret.txt"))).toBeInstanceOf(Error);
    expect(await thrown(() => f.delete("link/secret.txt"))).toBeInstanceOf(Error);
    expect(await thrown(() => f.upload("link/secret.txt", "pwned"))).toBeInstanceOf(Error);
    expect(readFileSync(outside, "utf8")).toBe("secret");
    await f.download("in/a.txt");
  });

  it("LocalFile root", async () => {
    const base = tempDir();
    const f = newLocalFile(join(base, "missing"));
    expect(isNotFound(await thrown(() => f.download("a.txt")))).toBe(true);
    await f.delete("a.txt");
    await f.upload("a.txt", "x");
    const file = join(base, "file");
    writeFileSync(file, "");
    expect(await thrown(() => newLocalFile(join(file, "root")).upload("a.txt", "x"))).toBeInstanceOf(Error);
    expect(await thrown(() => newLocalFile(file).upload("a.txt", "x"))).toBeInstanceOf(Error);
  });

  it("LocalFile.upload", async () => {
    const root = tempDir();
    const f = newLocalFile(root);
    await f.upload("a/b/c.txt", "nested");
    expect(readFileSync(join(root, "a/b/c.txt"), "utf8")).toBe("nested");
    expect(await thrown(() => f.upload("a/b/c.txt/d.txt", "x"))).toBeInstanceOf(Error);
    expect(await thrown(() => f.upload("a/b", "x"))).toBeInstanceOf(Error);
    expect(await thrown(() => f.upload("../e.txt", "x"))).toBeInstanceOf(Error);
    // Go's "Copy from failing reader" case has no counterpart: the body is a string or bytes.
  });

  it("newLocalFile", () => {
    const f = newLocalFile("/srv/up");
    expect(f).toBeInstanceOf(LocalFile);
    expect((f as LocalFile).root).toBe("/srv/up");
  });

  it("newS3File", () => {
    const c = newTestS3Client("http://127.0.0.1:1");
    const f = newS3File(c, "bkt");
    expect(f).toBeInstanceOf(S3File);
    expect((f as S3File).client).toBe(c);
    expect((f as S3File).bucket).toBe("bkt");
  });

  it("openLocalRoot", async () => {
    const d = tempDir();
    expect(is400(await thrown(() => openLocalRoot(d, "../x", false)))).toBe(true);
    const blocker = join(d, "file");
    writeFileSync(blocker, "x");
    expect(await thrown(() => openLocalRoot(join(blocker, "root"), "a.txt", true))).toBeInstanceOf(Error);
    expect(isNotFound(await thrown(() => openLocalRoot(join(d, "missing"), "a.txt", false)))).toBe(true);
    const created = join(d, "new");
    const [, name] = await openLocalRoot(created, "a/b.txt", true);
    expect(name).toBe(join("a", "b.txt"));
    expect(statSync(created).isDirectory()).toBe(true);
  });

  it("requireModel", () => {
    init(null);
    expect(() => requireModel()).toThrow();
    const m = newLocalFile(tempDir());
    init(m);
    expect(requireModel()).toBe(m);
  });

  it("S3File.delete", async () => {
    const srv = await testServer((req, res) => {
      const path = (req.url ?? "").split("?")[0];
      if (path === "/bkt/gone.txt") { res.statusCode = 404; res.end(); return; }
      if (path === "/bkt/nosuchkey.txt") {
        res.statusCode = 400;
        res.setHeader("Content-Type", "application/xml");
        res.end("<Error><Code>NoSuchKey</Code><Message>m</Message></Error>");
        return;
      }
      res.statusCode = req.method !== "DELETE" || path !== "/bkt/a.txt" ? 403 : 204;
      res.end();
    });
    try {
      const f = newS3File(newTestS3Client(srv.url), "bkt");
      await f.delete("a.txt");
      for (const missing of ["gone.txt", "nosuchkey.txt"]) await f.delete(missing);
      expect(await thrown(() => f.delete("other.txt"))).toBeInstanceOf(Error);
    } finally { await srv.close(); }
  });

  it("S3File.download", async () => {
    const srv = await testServer((req, res) => {
      if (req.method !== "GET" || (req.url ?? "").split("?")[0] !== "/bkt/a.txt") { res.statusCode = 404; res.end(); return; }
      res.end("hello");
    });
    try {
      const f = newS3File(newTestS3Client(srv.url), "bkt");
      expect(new TextDecoder().decode(await f.download("a.txt"))).toBe("hello");
      expect(await thrown(() => f.download("missing.txt"))).toBeInstanceOf(Error);
    } finally { await srv.close(); }
  });

  it("S3File.upload", async () => {
    let method = "", path = "", body = "";
    const srv = await testServer(async (req, res) => {
      body = await readBody(req);
      method = req.method ?? "";
      path = (req.url ?? "").split("?")[0];
      res.statusCode = 200;
      res.end();
    });
    const bad = await testServer((_req, res) => { res.statusCode = 403; res.end(); });
    try {
      await newS3File(newTestS3Client(srv.url), "bkt").upload("a/b.txt", "hello");
      expect(method).toBe("PUT");
      expect(path).toBe("/bkt/a/b.txt");
      expect(body).toContain("hello");
      expect(await thrown(() => newS3File(newTestS3Client(bad.url), "bkt").upload("k", "x"))).toBeInstanceOf(Error);
    } finally { await srv.close(); await bad.close(); }
  });

  it("Upload", async () => {
    const root = tempDir();
    init(newLocalFile(root));
    const ctx = newContext();
    const key = new InSpec({ name: "key", value: "a/b.txt" });
    const body = new InSpec({ name: "body", value: "hello" });
    await Upload(ctx, [key, body, new OutSpec({ name: "key", path: ["stored"] })]);
    expect(readFileSync(join(root, "a/b.txt"), "utf8")).toBe("hello");
    expect(ctx.get("stored")).toBe("a/b.txt");
    expect(await thrown(() => Upload(ctx, [body]))).toBeInstanceOf(Error);
    expect(await thrown(() => Upload(ctx, [key]))).toBeInstanceOf(Error);
    expect(await thrown(() => Upload(ctx, [key, body, new OutSpec({ name: "key" })]))).toBeInstanceOf(Error);
    expect(await thrown(() => Upload(ctx, [new InSpec({ name: "key", value: "a/b.txt/c" }), body]))).toBeInstanceOf(Error);
    init(null);
    expect(await thrown(() => Upload(ctx, [key, body]))).toBeInstanceOf(Error);
  });

  it("wrapNotFound", async () => {
    const srv = await testServer((req, res) => {
      const path = (req.url ?? "").split("?")[0];
      if (path === "/bkt/nokey") {
        res.statusCode = 404;
        res.setHeader("Content-Type", "application/xml");
        res.end("<Error><Code>NoSuchKey</Code><Message>gone</Message></Error>");
      } else if (path === "/bkt/gone") { res.statusCode = 404; res.end(); }
      else { res.statusCode = 403; res.end(); }
    });
    try {
      const f = newS3File(newTestS3Client(srv.url), "bkt");
      const s3Err = (key: string) => thrown(() => f.download(key));
      const noSuchKey = await s3Err("nokey");
      expect((noSuchKey as Error).name).toBe("NoSuchKey");
      const typed = Object.assign(new Error("NoSuchKey"), { name: "NoSuchKey" });
      for (const err of [new Error("open", { cause: enoent() }), noSuchKey, typed, await s3Err("gone")]) {
        const got = wrapNotFound(err);
        expect(got).toBeInstanceOf(ServiceError);
        expect((got as ServiceError).status).toBe(404);
        expect((got as ServiceError).code).toBe("not_found");
        expect((got as ServiceError).unwrap()).toBe(err);
      }
      for (const err of [new Error("boom"), await s3Err("denied")]) expect(wrapNotFound(err)).toBe(err);
    } finally { await srv.close(); }
  });
});
