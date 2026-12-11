import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { registryCheck } from "toulmin";
import { DefaultKeys, Funcs, Redacted } from "../../src/redact/index.js";

/** sensitive is the lookup Go's ReplaceAttr does: the lowercased key in the map. */
const sensitive = (keys: Record<string, boolean>, k: string): boolean => keys[k.toLowerCase()] === true;

describe("redact", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, fileURLToPath(new URL("../../src/redact", import.meta.url)))).not.toThrow();
  });

  it("Redacted", () => {
    expect(Redacted).toBe("[REDACTED]");
  });

  it("DefaultKeys kebab", () => {
    for (const k of ["refresh-token", "Access-Token", "password-hash", "secret-enc", "id-token", "id_token", "client_secret", "Cookie", "Set-Cookie", "private-key"]) {
      expect(sensitive(DefaultKeys, k), k).toBe(true);
    }
    for (const k of ["user-id", "email", "op"]) {
      expect(sensitive(DefaultKeys, k), k).toBe(false);
    }
  });

  it("DefaultKeys masks sensitive key", () => {
    expect(sensitive(DefaultKeys, "password")).toBe(true);
  });

  it("DefaultKeys masks uppercase key", () => {
    expect(sensitive(DefaultKeys, "Authorization")).toBe(true);
  });

  it("DefaultKeys preserves non-sensitive", () => {
    expect(sensitive(DefaultKeys, "op")).toBe(false);
  });

  it("DefaultKeys lists only lowercase keys", () => {
    expect(Object.keys(DefaultKeys)).toHaveLength(28);
    for (const k of Object.keys(DefaultKeys)) expect(k).toBe(k.toLowerCase());
  });
});
