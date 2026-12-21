import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { InSpec, newContext, OutSpec, registryCheck, type Specs } from "tangine";
import {
  ClearCookie, Cookie, File, Funcs, Header, JSON as JSONDo, JSONStatus, KindFile, KindJSON, KindNoContent, KindRedirect,
  NoContent, Redirect, Value, from, type ResponseCookie,
} from "../../src/response/index.js";
import {
  addCookie, baseName, canonicalHeaderKey, contentTypeOf, fileExt, hasDotDot, isRedirectStatus, optBool, optStrings,
  parseSameSite, readCookie, readFileData, setKind,
} from "../../src/response/helpers.js";

const dir = fileURLToPath(new URL("../../src/response", import.meta.url));
const inp = (name: string, value: unknown) => new InSpec({ name, value });
const cookie = (c: Partial<ResponseCookie>): ResponseCookie => ({
  name: "", value: "", path: "", domain: "", maxAge: 0, secure: false, httpOnly: false, sameSite: "Lax", ...c,
});
const get = (ctx: ReturnType<typeof newContext>) => from(ctx)[0];

describe("response", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("addCookie", () => {
    const ctx = newContext();
    addCookie(ctx, cookie({ name: "a" }));
    const before = get(ctx);
    addCookie(ctx, cookie({ name: "b" }));
    const got = get(ctx);
    expect(before.cookies).toHaveLength(1);
    expect(got.cookies).toHaveLength(2);
    expect(got.cookies![1].name).toBe("b");
  });

  it("ClearCookie", () => {
    const ctx = newContext();
    ClearCookie(ctx, [inp("name", "sid")]);
    ClearCookie(ctx, [inp("name", "r"), inp("path", "/auth"), inp("domain", "ex.com")]);
    const got = get(ctx);
    expect(got.cookies).toEqual([
      cookie({ name: "sid", path: "/", maxAge: -1, secure: true, httpOnly: true, sameSite: "Lax" }),
      cookie({ name: "r", path: "/auth", domain: "ex.com", maxAge: -1, secure: true, httpOnly: true, sameSite: "Lax" }),
    ]);
    expect(got.kind).toBe("");
    const bad: Specs[] = [[], [inp("name", "")], [inp("name", "a"), inp("path", 1)]];
    for (const s of bad) expect(() => ClearCookie(ctx, s)).toThrow();
  });

  it("contentTypeOf", () => {
    expect(contentTypeOf("a.json").startsWith("application/json")).toBe(true);
    expect(contentTypeOf("A.PDF")).toBe("application/pdf");
    expect(contentTypeOf("noext")).toBe("application/octet-stream");
    expect(fileExt("a/b.tar.gz")).toBe(".gz");
    expect(fileExt("a.d/b")).toBe("");
    expect(baseName("/srv/docs/r.pdf")).toBe("r.pdf");
    expect(baseName("/a/b/")).toBe("b");
    expect(baseName("///")).toBe("/");
    expect(baseName("")).toBe(".");
  });

  it("Cookie", () => {
    const ctx = newContext();
    NoContent(ctx, []);
    for (const n of ["a", "b"]) Cookie(ctx, [inp("name", n)]);
    const got = get(ctx);
    expect(got.kind).toBe(KindNoContent);
    expect(got.cookies).toHaveLength(2);
    expect(got.cookies![1].name).toBe("b");
    expect(() => Cookie(ctx, [])).toThrow();
  });

  it("File", () => {
    const ctx = newContext();
    File(ctx, [inp("content", "hi"), inp("filename", "a.txt")]);
    const got = get(ctx);
    expect(got.kind).toBe(KindFile);
    expect(got.status).toBe(0);
    expect(new TextDecoder().decode(got.file.content!)).toBe("hi");
    expect(got.file.disposition).toBe("attachment");
    expect(() => File(ctx, [])).toThrow();
  });

  it("from", () => {
    const ctx = newContext();
    expect(from(ctx)[1]).toBe(false);
    ctx.set("response", {});
    expect(from(ctx)[1]).toBe(false);
    ctx.set("response", new Value({ kind: KindJSON }));
    const [v, ok] = from(ctx);
    expect(ok).toBe(true);
    expect(v.kind).toBe(KindJSON);
  });

  it("hasDotDot", () => {
    const cases: [string, boolean][] = [
      ["uploads/../../etc/passwd", true],
      ["../secret", true],
      ["uploads\\..\\secret", true],
      ["/abs/..", true],
      ["uploads/a..b.txt", false],
      ["uploads/report.pdf", false],
      ["/var/data/x.csv", false],
    ];
    for (const [path, bad] of cases) {
      expect({ path, got: hasDotDot(path) }).toEqual({ path, got: bad });
      const f = () => File(newContext(), [inp("path", path)]);
      if (bad) expect(f).toThrow();
      else expect(f).not.toThrow();
    }
  });

  it("Header", () => {
    const ctx = newContext();
    const h = (n: string, v: string): Specs => [inp("name", n), inp("value", v)];
    Header(ctx, h("x-a", "1"));
    const before = get(ctx);
    Redirect(ctx, [inp("location", "/")]);
    Header(ctx, h("X-A", "2"));
    const got = get(ctx);
    expect(got.kind).toBe(KindRedirect);
    expect(got.headers!["X-A"]).toEqual(["1", "2"]);
    expect(before.headers!["X-A"]).toHaveLength(1);
    const bad: Specs[] = [[], h("", "v"), [inp("name", "n")]];
    for (const s of bad) expect(() => Header(ctx, s)).toThrow();
  });

  it("canonicalHeaderKey", () => {
    expect(canonicalHeaderKey("x-request-id")).toBe("X-Request-Id");
    expect(canonicalHeaderKey("CONTENT-TYPE")).toBe("Content-Type");
    expect(canonicalHeaderKey("bad key")).toBe("bad key");
  });

  it("isRedirectStatus", () => {
    const cases: [number, boolean][] = [[301, true], [302, true], [303, true], [307, true], [308, true], [300, false], [304, false], [200, false]];
    for (const [s, want] of cases) expect(isRedirectStatus(s)).toBe(want);
  });

  it("JSONStatus", () => {
    const ctx = newContext();
    const body = { job: "j1" };
    JSONStatus(ctx, [inp("status", 202), inp("body", body)]);
    let got = get(ctx);
    expect(got.kind).toBe(KindJSON);
    expect(got.status).toBe(202);
    expect(got.body).toEqual(body);
    JSONStatus(ctx, [inp("status", 201)]);
    got = get(ctx);
    expect(got.status).toBe(201);
    expect(got.body).toEqual({});
    const bad: Specs[] = [[], [inp("status", 99)], [inp("status", 600)], [inp("status", 200), inp("body", "x")]];
    for (const s of bad) expect(() => JSONStatus(ctx, s)).toThrow();
  });

  it("JSON", () => {
    const ctx = newContext();
    ctx.set("user", { id: 7, email: "a@b.c" });
    Header(ctx, [inp("name", "X-A"), inp("value", "1")]);
    const specs: Specs = [
      new InSpec({ name: "user", path: ["user"] }),
      new InSpec({ name: "id", path: ["user", "id"] }),
      inp("access_token", "tok"),
      inp("total", 3),
      new InSpec({ name: "missing", path: ["nope"] }),
      new OutSpec({ name: "x", path: ["x"] }),
    ];
    JSONDo(ctx, specs);
    const got = get(ctx);
    expect(got.kind).toBe(KindJSON);
    expect(got.status).toBe(0);
    expect(got.body).toEqual({ user: { id: 7, email: "a@b.c" }, id: 7, access_token: "tok", total: 3, missing: null });
    expect(got.headers!["X-A"]).toEqual(["1"]);
    expect(ctx.get("x")).toBeUndefined();
    JSONDo(ctx, []);
    expect(get(ctx).body).toEqual({});
  });

  it("NoContent", () => {
    const ctx = newContext();
    Cookie(ctx, [inp("name", "a")]);
    JSONDo(ctx, [inp("x", "1")]);
    NoContent(ctx, []);
    const got = get(ctx);
    expect(got.kind).toBe(KindNoContent);
    expect(got.status).toBe(204);
    expect(got.body).toBeNull();
    expect(got.cookies).toHaveLength(1);
  });

  it("optBool", () => {
    const ctx = newContext();
    expect(optBool(ctx, [], "s", true)).toBe(true);
    expect(optBool(ctx, [inp("s", false)], "s", true)).toBe(false);
    expect(() => optBool(ctx, [inp("s", "no")], "s", true)).toThrow();
  });

  it("optStrings", () => {
    const ctx = newContext();
    expect(optStrings(ctx, [inp("a", "x")], "a", "b")).toEqual({ a: "x", b: "" });
    expect(() => optStrings(ctx, [inp("a", 1)], "a")).toThrow();
  });

  it("parseSameSite", () => {
    const cases: [string, string][] = [["", "Lax"], ["Lax", "Lax"], ["strict", "Strict"], ["NONE", "None"]];
    for (const [s, want] of cases) expect(parseSameSite(s)).toBe(want);
    expect(() => parseSameSite("loose")).toThrow('response: Cookie: same-site "loose" is not lax, strict or none');
  });

  it("readCookie", () => {
    const ctx = newContext();
    expect(readCookie(ctx, [inp("name", "sid"), inp("value", "v")]))
      .toEqual(cookie({ name: "sid", value: "v", path: "/", secure: true, httpOnly: true, sameSite: "Lax" }));
    expect(readCookie(ctx, [inp("name", "c"), inp("path", "/api"), inp("domain", "ex.com"), inp("max-age", 60),
      inp("secure", true), inp("http-only", false), inp("same-site", "none")]))
      .toEqual(cookie({ name: "c", path: "/api", domain: "ex.com", maxAge: 60, secure: true, sameSite: "None" }));
    const name = inp("name", "c");
    const bad: Specs[] = [
      [],
      [inp("name", "")],
      [name, inp("value", 1)],
      [name, inp("max-age", "1")],
      [name, inp("secure", "yes")],
      [name, inp("http-only", "yes")],
      [name, inp("same-site", "x")],
      [name, inp("same-site", "none"), inp("secure", false)],
    ];
    for (const s of bad) expect(() => readCookie(ctx, s)).toThrow();
  });

  it("readFileData", () => {
    const ctx = newContext();
    ctx.set("data", "PDF");
    const good: [Specs, object][] = [
      [[inp("path", "/srv/docs/r.pdf")],
        { path: "/srv/docs/r.pdf", content: null, filename: "r.pdf", contentType: "application/pdf", disposition: "attachment" }],
      [[new InSpec({ name: "content", path: ["data"] }), inp("filename", "x.unknownext"), inp("disposition", "inline")],
        { path: "", content: new TextEncoder().encode("PDF"), filename: "x.unknownext", contentType: "application/octet-stream", disposition: "inline" }],
      [[inp("path", "/a/b"), inp("filename", "c.bin"), inp("content-type", "text/csv")],
        { path: "/a/b", content: null, filename: "c.bin", contentType: "text/csv", disposition: "attachment" }],
    ];
    for (const [specs, want] of good) expect(readFileData(ctx, specs)).toEqual(want);
    const bad: Specs[] = [
      [],
      [inp("path", "/a"), inp("content", "x")],
      [inp("path", 1)],
      [inp("path", "/srv/../etc/passwd")],
      [inp("path", "/a"), inp("disposition", "download")],
    ];
    for (const s of bad) expect(() => readFileData(ctx, s)).toThrow();
  });

  it("Redirect", () => {
    const ctx = newContext();
    const loc = inp("location", "/home");
    Redirect(ctx, [loc]);
    let got = get(ctx);
    expect([got.kind, got.status, got.location]).toEqual([KindRedirect, 302, "/home"]);
    Redirect(ctx, [loc, inp("status", 303)]);
    got = get(ctx);
    expect(got.status).toBe(303);
    const bad: Specs[] = [[], [inp("location", "")], [loc, inp("status", "x")], [loc, inp("status", 200)]];
    for (const s of bad) expect(() => Redirect(ctx, s)).toThrow();
  });

  it("setKind", () => {
    const ctx = newContext();
    ctx.set("response", new Value({ kind: KindJSON, body: { a: 1 }, headers: { X: ["1"] }, cookies: [cookie({ name: "c" })] }));
    setKind(ctx, { kind: KindNoContent, status: 204 });
    const got = get(ctx);
    expect(got.kind).toBe(KindNoContent);
    expect(got.body).toBeNull();
    expect(got.headers!["X"]).toEqual(["1"]);
    expect(got.cookies).toHaveLength(1);
  });
});
