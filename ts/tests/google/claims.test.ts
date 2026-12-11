// Ports of the Go tests for the claims side: TestClaim, TestClaimsExp,
// TestClaimsFact, TestIdentityParts, the counter rule tests, TestGoogleVouches,
// TestClaimsGraph, TestFirstRebuttal, TestCheckClaims, TestCheckClaimsMessages,
// TestValidateClaims, TestValidateClaimsOutput, TestValidateClaimsRejects.
import { afterEach, describe, it, expect, vi } from "vitest";
import { Graph, newContext, InSpec, OutSpec, type Context, type Specs, type TraceEntry } from "toulmin";
import { ValidateClaims } from "../../src/google/index.js";
import {
  audienceMismatch, checkClaims, claim, claims, claimsExp, claimsFact, emailNotVerified, firstRebuttal,
  googleVouches, identityParts, invalidExp, missingIdentity, tokenExpired, unexpectedIssuer,
} from "../../src/google/claims.js";
import { statusOf, testClientID, validate, validInfo } from "./helpers.js";

afterEach(() => {
  vi.unstubAllEnvs();
});

const nowSec = () => Math.floor(Date.now() / 1000);

function ctxWith(info: unknown, extra: Record<string, unknown> = {}): Context {
  const ctx = newContext();
  ctx.set("tokeninfo", info);
  for (const [k, v] of Object.entries(extra)) ctx.set(k, v);
  return ctx;
}

/** thrown returns the message of what f throws ("" when nothing). */
function thrown(f: () => unknown): string {
  try {
    f();
  } catch (e) {
    return (e as Error).message;
  }
  return "";
}

/** cyclicGraph is a graph whose evaluation fails (rule and counter attack each other). */
function cyclicGraph(): Graph {
  const ok = (): [number, unknown] => [1, null];
  const no = (): [number, unknown] => [1, null];
  const g = new Graph("cyclic");
  const a = g.rule(ok);
  const b = g.counter(no);
  a.attacks(b);
  b.attacks(a);
  return g;
}

/** withGraph swaps the claims graph for g while f runs. */
function withGraph(g: Graph, f: () => void): void {
  const saved = claims.graph;
  claims.graph = g;
  try {
    f();
  } finally {
    claims.graph = saved;
  }
}

describe("google claims helpers", () => {
  it("claim", () => {
    const m = { sub: "123", exp: 9 };
    expect(claim(m, "sub")).toBe("123");
    expect(claim(m, "email")).toBe("");
    expect(claim(m, "exp")).toBe("");
    expect(claim(null, "sub")).toBe("");
  });

  it("claimsExp", () => {
    const cases: [string, Record<string, unknown>, bigint, boolean][] = [
      ["integer", { exp: "1700000000" }, 1700000000n, true],
      ["padded", { exp: " 42 " }, 42n, true],
      ["not an integer", { exp: "soon" }, 0n, false],
      ["missing", {}, 0n, false],
      ["out of int64 range", { exp: "9223372036854775808" }, 0n, false],
    ];
    for (const [name, info, exp, ok] of cases) {
      expect(claimsExp(ctxWith(info)), name).toEqual([exp, ok]);
    }
  });

  it("claimsFact", () => {
    expect(claimsFact(ctxWith({ aud: "app" }), "aud")).toBe("app");
    expect(claimsFact(newContext(), "aud")).toBe("");
    expect(claimsFact(ctxWith("aud=app"), "aud")).toBe("");
  });

  it("identityParts", () => {
    const cases: [string, string, string, string, string, number, boolean][] = [
      ["valid", " 123 ", " Person@Gmail.com ", "123", "person@gmail.com", 6, true],
      ["blank sub", " ", "a@b.c", "", "a@b.c", 1, false],
      ["no at", "1", "person", "1", "person", -1, false],
      ["at first", "1", "@b.c", "1", "@b.c", 0, false],
      ["at last", "1", "a@", "1", "a@", 1, false],
      ["long email", "1", "a".repeat(250) + "@x.com", "1", "a".repeat(250) + "@x.com", 250, false],
      ["long sub", "1".repeat(256), "a@b.c", "1".repeat(256), "a@b.c", 1, false],
      ["byte index", "1", "가@b.c", "1", "가@b.c", 3, true],
    ];
    for (const [name, sub, email, wantSub, wantEmail, wantAt, ok] of cases) {
      expect(identityParts(sub, email), name).toEqual([wantSub, wantEmail, wantAt, ok]);
    }
  });
});

describe("google claims rules", () => {
  type Case = [string, unknown, number];
  function check(fn: (ctx: Context) => [number, unknown], cases: Case[], msg: string, extra: Record<string, unknown> = {}) {
    for (const [name, info, want] of cases) {
      const [got, ev] = fn(ctxWith(info, extra));
      expect(got, name).toBe(want);
      if (want === 1) expect((ev as Error).message, name).toBe(msg);
      else expect(ev, name).toBeNull();
    }
  }

  it("audienceMismatch", () => {
    check(audienceMismatch, [
      ["same audience", { aud: "app" }, -1],
      ["other audience", { aud: "other" }, 1],
      ["no aud", {}, 1],
    ], "google: audience mismatch", { "client-id": "app" });
  });

  it("emailNotVerified", () => {
    check(emailNotVerified, [
      ["verified", { "email-verified": "true" }, -1],
      ["not verified", { "email-verified": "false" }, 1],
      ["upper case", { "email-verified": "TRUE" }, 1],
    ], "google: email not verified");
  });

  it("googleVouches", () => {
    expect(googleVouches()).toEqual([1, null]);
  });

  it("invalidExp", () => {
    check(invalidExp, [
      ["integer exp", { exp: "1700000000" }, -1],
      ["non-integer exp", { exp: "tomorrow" }, 1],
      ["missing exp", {}, 1],
    ], "google: invalid exp");
  });

  it("missingIdentity", () => {
    check(missingIdentity, [
      ["identity", { sub: "1", email: "a@b.c" }, -1],
      ["blank sub", { sub: " ", email: "a@b.c" }, 1],
      ["bad email", { sub: "1", email: "a" }, 1],
    ], "google: missing subject or email");
  });

  it("tokenExpired", () => {
    check(tokenExpired, [
      ["future", { exp: "1001" }, -1],
      ["unparsable", { exp: "x" }, -1],
      ["now", { exp: "1000" }, 1],
      ["past", { exp: "999" }, 1],
    ], "google: token expired", { now: 1000 });
  });

  it("unexpectedIssuer", () => {
    check(unexpectedIssuer, [
      ["bare issuer", { iss: "accounts.google.com" }, -1],
      ["https issuer", { iss: "https://accounts.google.com" }, -1],
      ["http issuer", { iss: "http://accounts.google.com" }, 1],
      ["other issuer", { iss: "evil.example" }, 1],
    ], "google: unexpected issuer");
  });
});

describe("google claims judgment", () => {
  it("claimsGraph", () => {
    expect(firstRebuttal(null).message).toBe("google: claims rejected");
    withGraph(cyclicGraph(), () => {
      expect(() => checkClaims(validInfo(), testClientID)).toThrow();
    });
  });

  it("firstRebuttal", () => {
    const first = new Error("first");
    const second = new Error("second");
    const e = (role: string, activated: boolean, evidence: unknown): TraceEntry =>
      ({ name: "r", role, activated, ruleVerdict: 1, qualifier: 1, verdict: 0, evidence });
    expect(firstRebuttal(null).message).toBe("google: claims rejected");
    expect(firstRebuttal([e("rule", true, first), e("counter", false, first), e("counter", true, "text")]).message)
      .toBe("google: claims rejected");
    expect(firstRebuttal([e("counter", false, second), e("counter", true, first), e("counter", true, second)])).toBe(first);
  });

  it("checkClaims", () => {
    expect(checkClaims(validInfo(), testClientID)).toEqual({ "sub": "1234567890", "email": "person@gmail.com", "display-name": "홍길동" });

    const info = validInfo();
    info.name = "  ";
    expect(checkClaims(info, testClientID)["display-name"]).toBe("person");

    info.name = "가".repeat(150);
    expect(checkClaims(info, testClientID)["display-name"]).toBe("가".repeat(100));

    withGraph(cyclicGraph(), () => {
      expect(() => checkClaims(validInfo(), testClientID)).toThrow();
    });
  });

  it("checkClaims messages", () => {
    const past = String(nowSec() - 60);
    const cases: [string, (m: Record<string, unknown>) => void, string][] = [
      ["audience", (m) => { m.aud = "x"; }, "google: audience mismatch"],
      ["issuer", (m) => { m.iss = "x"; }, "google: unexpected issuer"],
      ["invalid exp", (m) => { m.exp = "x"; }, "google: invalid exp"],
      ["expired", (m) => { m.exp = past; }, "google: token expired"],
      ["unverified", (m) => { m["email-verified"] = "false"; }, "google: email not verified"],
      ["identity", (m) => { m.sub = ""; }, "google: missing subject or email"],
      ["all wrong", (m) => { Object.assign(m, { "aud": "x", "iss": "x", "exp": "x", "email-verified": "false", "sub": "" }); }, "google: audience mismatch"],
      ["iss and later", (m) => { Object.assign(m, { iss: "x", exp: past, sub: "" }); }, "google: unexpected issuer"],
      ["invalid exp and later", (m) => { Object.assign(m, { "exp": "x", "email-verified": "false" }); }, "google: invalid exp"],
      ["expired and later", (m) => { Object.assign(m, { exp: past, email: "bad" }); }, "google: token expired"],
      ["unverified and identity", (m) => { Object.assign(m, { "email-verified": "no", "email": "bad" }); }, "google: email not verified"],
    ];
    for (const [name, mutate, want] of cases) {
      const info = validInfo();
      mutate(info);
      expect(thrown(() => checkClaims(info, testClientID)), name).toBe(want);
    }
    expect(thrown(() => checkClaims(validInfo(), ""))).toBe("google: client id is not configured");
    expect(thrown(() => checkClaims(null, testClientID))).toBe("google: audience mismatch");
  });
});

describe("google ValidateClaims", () => {
  it("ValidateClaims", () => {
    vi.stubEnv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", " " + testClientID + " ");
    for (const iss of ["accounts.google.com", "https://accounts.google.com"]) {
      const info = validInfo();
      info.iss = iss;
      const [got, err] = validate(info);
      expect(err, iss).toBeUndefined();
      expect(got, iss).toEqual({ "sub": "1234567890", "email": "person@gmail.com", "display-name": "홍길동" });
    }
    const info = validInfo();
    info.name = "  ";
    expect(validate(info)[0]?.["display-name"]).toBe("person");
    info.name = "가".repeat(150);
    expect([...(validate(info)[0]?.["display-name"] as string)].length).toBe(100);
  });

  it("ValidateClaims output", () => {
    vi.stubEnv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", testClientID);
    const ctx = newContext();
    ValidateClaims(ctx, [
      new InSpec({ name: "tokeninfo", value: validInfo() }),
      new InSpec({ name: "client-id-env", value: "TANGOSTD_GOOGLE_TEST_CLIENT_ID" }),
      new OutSpec({ name: "google", path: ["g"] }),
    ]);
    const g = ctx.get("g") as Record<string, unknown>;
    expect(g.sub).toBe("1234567890");
    expect(g.email).toBe("person@gmail.com");
  });

  it("ValidateClaims rejects", () => {
    vi.stubEnv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", testClientID);
    const cases: Record<string, (m: Record<string, unknown>) => void> = {
      "wrong audience": (m) => { m.aud = "other.apps.googleusercontent.com"; },
      "empty audience": (m) => { m.aud = ""; },
      "wrong issuer": (m) => { m.iss = "https://evil.example"; },
      "http issuer": (m) => { m.iss = "http://accounts.google.com"; },
      "expired": (m) => { m.exp = String(nowSec() - 60); },
      "expires now": (m) => { m.exp = String(nowSec()); },
      "non-numeric exp": (m) => { m.exp = "tomorrow"; },
      "exp not a string": (m) => { m.exp = 9999999999; },
      "email not verified": (m) => { m["email-verified"] = "false"; },
      "email verified case": (m) => { m["email-verified"] = "TRUE"; },
      "missing sub": (m) => { m.sub = " "; },
      "too long sub": (m) => { m.sub = "1".repeat(256); },
      "missing email": (m) => { delete m.email; },
      "email without at": (m) => { m.email = "person"; },
      "email starts with at": (m) => { m.email = "@gmail.com"; },
      "email ends with at": (m) => { m.email = "person@"; },
      "too long email": (m) => { m.email = "a".repeat(250) + "@x.com"; },
    };
    for (const [name, mutate] of Object.entries(cases)) {
      const info = validInfo();
      mutate(info);
      expect(statusOf(validate(info)[1]), name).toBe(401);
    }
    vi.stubEnv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", "");
    const info = validInfo();
    info.aud = "";
    expect(statusOf(validate(info)[1])).toBe(401);

    const ctx = newContext();
    const inputs: Specs[] = [
      [new InSpec({ name: "client-id-env", value: "X" })],
      [new InSpec({ name: "tokeninfo", value: validInfo() })],
      [new InSpec({ name: "tokeninfo", value: "x" }), new InSpec({ name: "client-id-env", value: "X" })],
    ];
    for (const specs of inputs) {
      let err: unknown;
      try {
        ValidateClaims(ctx, specs);
      } catch (e) {
        err = e;
      }
      expect(err).toBeInstanceOf(Error);
      expect(statusOf(err)).toBe(0);
    }
  });
});
