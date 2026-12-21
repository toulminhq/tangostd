import { describe, it, expect, afterEach } from "vitest";
import { fileURLToPath } from "node:url";
import { registryCheck } from "tangine";
import { Funcs, get, mustGet } from "../../src/config/index.js";

const keys = ["TEST_CONFIG_GET_ENV", "TEST_CONFIG_MUST_ENV", "TEST_CONFIG_KEY", "TEST_CONFIG_MUST", "TEST_CONFIG_MISSING", "TEST_CONFIG_PANIC"];

describe("config", () => {
  afterEach(() => {
    for (const k of keys) delete process.env[k];
  });

  it("Funcs", () => {
    expect(() => registryCheck(Funcs, fileURLToPath(new URL("../../src/config", import.meta.url)))).not.toThrow();
  });

  it("get", () => {
    process.env.TEST_CONFIG_GET_ENV = "hello";
    expect(get("TEST_CONFIG_GET_ENV")).toBe("hello");
    expect(get("TEST_CONFIG_GET_ENV_UNSET")).toBe("");
    process.env.TEST_CONFIG_KEY = "hello";
    expect(get("TEST_CONFIG_KEY")).toBe("hello");
    expect(get("TEST_CONFIG_MISSING")).toBe("");
  });

  it("mustGet", () => {
    process.env.TEST_CONFIG_MUST_ENV = "value";
    expect(mustGet("TEST_CONFIG_MUST_ENV")).toBe("value");
    process.env.TEST_CONFIG_MUST_ENV = "";
    expect(() => mustGet("TEST_CONFIG_MUST_ENV")).toThrow("required env var not set");
    expect(() => mustGet("TEST_CONFIG_PANIC")).toThrow();
  });
});
