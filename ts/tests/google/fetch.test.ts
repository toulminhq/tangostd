// Ports of the Go tests for the tokeninfo request side: TestFuncs,
// TestAllowedTokeninfoURL, TestBaseURL, TestCurrentClient, TestGetTokeninfo,
// TestFetchTokeninfo, TestFetchTokeninfoErrors, TestIsBase64URLPart,
// TestIsJWTShape. Every request goes to an injected fake fetch.
import { afterEach, describe, it, expect, vi } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, InSpec, OutSpec, type Specs } from "toulmin";
import { FetchTokeninfo, Funcs, init } from "../../src/google/index.js";
import { currentFetch } from "../../src/google/client.js";
import { defaultBaseURL, maxBodyLen, maxTokenLen } from "../../src/google/consts.js";
import { isBase64URLPart, isJWTShape } from "../../src/google/shape.js";
import { allowedTokeninfoURL, baseURL, decodeTokeninfo, getTokeninfo } from "../../src/google/tokeninfo.js";
import { caught, downGoogle, fakeGoogle, statusOf } from "./helpers.js";

const dir = fileURLToPath(new URL("../../src/google", import.meta.url));

afterEach(() => {
  init(null);
  vi.unstubAllEnvs();
});

describe("google fetch", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("allowedTokeninfoURL", async () => {
    const cases: [string, boolean][] = [
      ["https://oauth2.googleapis.com", true],
      ["https://mock.test:8443", true],
      ["http://127.0.0.1:18090", true],
      ["http://localhost:18090", true],
      ["http://[::1]:18090", true],
      ["http://[::ffff:127.0.0.1]:18090", true],
      ["http://mock.test:9", false],
      ["http://10.0.0.5", false],
      ["http://[::ffff:10.0.0.5]", false],
      ["ftp://127.0.0.1", false],
    ];
    for (const [base, ok] of cases) {
      expect(allowedTokeninfoURL(new URL(base + "/tokeninfo")), base).toBe(ok);
    }

    const ctx = newContext();
    const specs: Specs = [
      new InSpec({ name: "id-token", value: "a.b.c" }),
      new InSpec({ name: "base-url-env", value: "TANGOSTD_GOOGLE_TEST_BASE" }),
      new OutSpec({ name: "tokeninfo", path: ["info"] }),
    ];
    const seen = fakeGoogle(200, `{"aud":"x"}`);
    vi.stubEnv("TANGOSTD_GOOGLE_TEST_BASE", "http://attacker.test");
    expect(statusOf(await caught(() => FetchTokeninfo(ctx, specs)))).toBe(401);
    expect(seen.length).toBe(0);
    vi.stubEnv("TANGOSTD_GOOGLE_TEST_BASE", "http://127.0.0.1:9");
    expect(await caught(() => FetchTokeninfo(ctx, specs))).toBeUndefined();
    expect(seen.length).toBe(1);
    fakeGoogle(302, `{"aud":"x"}`);
    expect(statusOf(await caught(() => FetchTokeninfo(ctx, specs)))).toBe(401);
    fakeGoogle(200, `{"name":"` + "a".repeat(maxBodyLen) + `"}`);
    expect(statusOf(await caught(() => FetchTokeninfo(ctx, specs)))).toBe(401);
  });

  it("baseURL", () => {
    const env = "TANGOSTD_GOOGLE_TEST_BASE_URL";
    const cases: [string, string, string, string][] = [
      ["no variable name", "", "", defaultBaseURL],
      ["unset or blank", env, "  ", defaultBaseURL],
      ["trimmed", env, " http://127.0.0.1:8080// ", "http://127.0.0.1:8080"],
    ];
    for (const [name, envName, value, want] of cases) {
      vi.stubEnv(env, value);
      expect(baseURL(envName), name).toBe(want);
    }
  });

  it("currentFetch", () => {
    init(null);
    expect(currentFetch()).toBe(globalThis.fetch);
    const f = (async () => new Response("")) as typeof fetch;
    init(f);
    expect(currentFetch()).toBe(f);
  });

  it("getTokeninfo", async () => {
    await expect(getTokeninfo("http://[::1", "a.b.c")).rejects.toThrow();
    let seen = fakeGoogle(200, `{}`);
    await expect(getTokeninfo("http://example.com", "a.b.c")).rejects.toThrow(
      `google tokeninfo: base "http://example.com" is neither https nor a loopback http address`,
    );
    expect(seen.length).toBe(0);

    downGoogle();
    await expect(getTokeninfo(defaultBaseURL, "a.b.c")).rejects.toThrow("down");

    fakeGoogle(400, `{"error":"invalid_token"}`);
    await expect(getTokeninfo(defaultBaseURL, "a.b.c")).rejects.toThrow("google tokeninfo: status 400");

    fakeGoogle(200, `not json`);
    await expect(getTokeninfo(defaultBaseURL, "a.b.c")).rejects.toThrow("google tokeninfo: decode: ");

    seen = fakeGoogle(200, `{"iss":"accounts.google.com","aud":"app","sub":"1","email":"a@b.c","email_verified":"true","exp":"9","name":"A"}`);
    const info = await getTokeninfo("http://127.0.0.1:9", "a.b.c");
    expect(info).toEqual({ iss: "accounts.google.com", aud: "app", sub: "1", email: "a@b.c", emailVerified: "true", exp: "9", name: "A" });
    expect(seen.length).toBe(1);
    expect(seen[0].url).toBe("http://127.0.0.1:9/tokeninfo?id_token=a.b.c");
  });

  // TS-only: decodeTokeninfo stands in for Go's json.Decode into the tokeninfo struct.
  it("decodeTokeninfo", () => {
    const empty = { iss: "", aud: "", sub: "", email: "", emailVerified: "", exp: "", name: "" };
    expect(decodeTokeninfo("null")).toEqual(empty);
    expect(decodeTokeninfo(`{"ISS":"x","Email_Verified":"true","aud":null,"other":1}`)).toEqual({ ...empty, iss: "x", emailVerified: "true" });
    expect(() => decodeTokeninfo(`{"exp":9}`)).toThrow("tokeninfo.exp of type string");
    expect(() => decodeTokeninfo(`[]`)).toThrow("cannot unmarshal array");
    expect(() => decodeTokeninfo(`"x"`)).toThrow("cannot unmarshal string");
  });

  it("FetchTokeninfo", async () => {
    const seen = fakeGoogle(200, `{"iss":"https://accounts.google.com","aud":"cid","sub":"42","email":"a@b.c","email_verified":"true","exp":"9999999999","name":"A"}`);
    const ctx = newContext();
    const out = new OutSpec({ name: "tokeninfo", path: ["info"] });
    await FetchTokeninfo(ctx, [new InSpec({ name: "id-token", value: "aaa.bbb-_.ccc" }), out]);
    const r = new URL(seen[0].url);
    expect(seen[0].method).toBe("GET");
    expect(r.host).toBe("oauth2.googleapis.com");
    expect(r.pathname).toBe("/tokeninfo");
    expect(r.searchParams.get("id_token")).toBe("aaa.bbb-_.ccc");
    expect(ctx.get("info")).toEqual({
      "iss": "https://accounts.google.com", "aud": "cid", "sub": "42", "email": "a@b.c",
      "email-verified": "true", "exp": "9999999999", "name": "A",
    });

    vi.stubEnv("TANGOSTD_GOOGLE_TEST_BASE", " http://127.0.0.1:9/ ");
    const base = new InSpec({ name: "base-url-env", value: "TANGOSTD_GOOGLE_TEST_BASE" });
    await FetchTokeninfo(ctx, [new InSpec({ name: "id-token", value: "a.b.c" }), base, out]);
    const u1 = new URL(seen[1].url);
    expect(u1.host).toBe("127.0.0.1:9");
    expect(u1.pathname).toBe("/tokeninfo");

    vi.stubEnv("TANGOSTD_GOOGLE_TEST_BASE", "");
    await FetchTokeninfo(ctx, [new InSpec({ name: "id-token", value: "a.b.c" }), base]);
    expect(new URL(seen[2].url).host).toBe("oauth2.googleapis.com");
  });

  it("FetchTokeninfo errors", async () => {
    const ctx = newContext();
    const tok = (s: string): Specs => [new InSpec({ name: "id-token", value: s })];
    const seen = fakeGoogle(200, `{}`);
    for (const bad of ["", "abc", "a.b", "a.b.c.d", "a..c", "a.b.c&aud=x", "a.b.c#x", "a b.c.d", "가.나.다", "a".repeat(4095) + ".b.c"]) {
      expect(statusOf(await caught(() => FetchTokeninfo(ctx, tok(bad)))), bad).toBe(401);
    }
    expect(seen.length).toBe(0);
    fakeGoogle(400, `{"error":"invalid_token"}`);
    expect(statusOf(await caught(() => FetchTokeninfo(ctx, tok("a.b.c"))))).toBe(401);
    fakeGoogle(200, `not json`);
    expect(statusOf(await caught(() => FetchTokeninfo(ctx, tok("a.b.c"))))).toBe(401);
    downGoogle();
    expect(statusOf(await caught(() => FetchTokeninfo(ctx, tok("a.b.c"))))).toBe(401);
    vi.stubEnv("TANGOSTD_GOOGLE_TEST_BASE", "http://[::1");
    expect(statusOf(await caught(() => FetchTokeninfo(ctx, [...tok("a.b.c"), new InSpec({ name: "base-url-env", value: "TANGOSTD_GOOGLE_TEST_BASE" })])))).toBe(401);
    fakeGoogle(200, `{}`);
    expect(await caught(() => FetchTokeninfo(ctx, [...tok("a.b.c"), new OutSpec({ name: "tokeninfo" })]))).toBeInstanceOf(Error);
    for (const specs of [[], tok("a.b.c").slice(0, 0), [...tok("a.b.c"), new InSpec({ name: "base-url-env", value: 1 })]] as Specs[]) {
      const err = await caught(() => FetchTokeninfo(ctx, specs));
      expect(err).toBeInstanceOf(Error);
      expect(statusOf(err)).toBe(0);
    }
  });

  it("isBase64URLPart", () => {
    const cases: [string, boolean][] = [["", false], ["AZaz09-_", true], ["ab=", false], ["a+b", false], ["가", false]];
    for (const [part, want] of cases) expect(isBase64URLPart(part), part).toBe(want);
  });

  it("isJWTShape", () => {
    const cases: [string, string, boolean][] = [
      ["jwt", "aa.bb.cc", true],
      ["empty", "", false],
      ["too long", "a".repeat(maxTokenLen - 3) + ".b.c", false],
      ["two parts", "a.b", false],
      ["four parts", "a.b.c.d", false],
      ["empty part", "a..c", false],
      ["bad character", "a.b.c&x", false],
    ];
    for (const [name, token, want] of cases) expect(isJWTShape(token), name).toBe(want);
  });
});
