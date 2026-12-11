import { describe, it, expect, afterEach } from "vitest";
import { fileURLToPath } from "node:url";
import { mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { registryCheck } from "toulmin";
import { Funcs, init, ownerships, type OwnershipMapping } from "../../src/authz/index.js";
import { state } from "../../src/authz/state.js";

const envKeys = ["DISABLE_AUTHZ", "OPA_POLICY_PATH"] as const;
const savedEnv = Object.fromEntries(envKeys.map((k) => [k, process.env[k]]));

describe("authz", () => {
  afterEach(() => {
    state.policy = "";
    state.ownerships = null;
    for (const k of envKeys) {
      if (savedEnv[k] === undefined) delete process.env[k];
      else process.env[k] = savedEnv[k];
    }
  });

  it("Funcs", () => {
    expect(() => registryCheck(Funcs, fileURLToPath(new URL("../../src/authz", import.meta.url)))).not.toThrow();
  });

  it("Init", () => {
    const maps: OwnershipMapping[] = [{ resource: "gig", table: "gigs", column: "client_id" }];

    process.env.DISABLE_AUTHZ = "1";
    expect(() => init("", maps)).not.toThrow();
    expect(state.ownerships?.length).toBe(1);
    expect(state.policy).toBe("");
    process.env.DISABLE_AUTHZ = "";

    process.env.OPA_POLICY_PATH = "";
    expect(() => init("", null)).toThrow("OPA policy path is required");

    const dir = mkdtempSync(join(tmpdir(), "authz-"));
    expect(() => init(join(dir, "missing.rego"), null)).toThrow("read OPA policy ");

    const policy = join(dir, "policy.rego");
    writeFileSync(policy, "package authz\n", { mode: 0o600 });
    process.env.OPA_POLICY_PATH = policy;
    expect(() => init("", maps)).not.toThrow();
    expect(state.policy).toBe("package authz\n");
  });

  it("Ownerships", () => {
    process.env.DISABLE_AUTHZ = "1";
    const maps: OwnershipMapping[] = [
      { resource: "gig", table: "gigs", column: "client_id" },
      { resource: "proposal", table: "proposals", column: "freelancer_id" },
    ];
    init("", maps);
    const got = ownerships();
    expect(got?.length).toBe(2);
    expect(got?.[1]?.column).toBe("freelancer_id");
  });
});
