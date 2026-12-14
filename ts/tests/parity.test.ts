import { it, expect, vi, afterEach } from "vitest";
import { mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { spawnSync } from "node:child_process";
import { Graph, InSpec, OutSpec, arg, newContext, type Context, type Specs } from "toulmin";
import { HasDuplicates, HasKey, MatchesPattern, CountExceeds, Each } from "../src/expression/index.js";
import { SendAccountMail, SendSecurityNotice, SendTemplateEmail } from "../src/mail/index.js";
import { Check, init } from "../src/authz/index.js";
import { newFlags } from "../src/feature/index.js";
import { Pricer, DiscountSpec } from "../src/price/index.js";

const input = (data: Record<string, unknown>) => Object.entries(data).map(([name, value]) => new InSpec({ name, value }));
const ctx = newContext();
afterEach(() => { vi.unstubAllEnvs(); });

it("uses all active results and traces and excludes neutral discounts", () => {
  const graph = new Graph("multiple");
  graph.rule(() => [1, new DiscountSpec({ fixed: 3 })]);
  graph.rule(() => [0, new DiscountSpec({ fixed: 7 })]);
  const flags = newFlags();
  flags.register("multiple", graph);
  expect(flags.isEnabled("multiple", {})).toBe(false);
  const result = flags.evaluateTrace("multiple", {});
  expect(result.verdict).toBe(0);
  expect(result.trace).toHaveLength(2);
  expect(new Pricer(graph).evaluate({ basePrice: 20 }, {}).finalPrice).toBe(17);
});

it("reports the first duplicate, validates the tail, and avoids exposing map values", () => {
  expect(HasDuplicates(ctx, input({ list: ["", "", "x", "x"] }))).toEqual([1, { where: "list", expected: "duplicate string", actual: "" }]);
  expect(HasDuplicates(ctx, input({ list: ["a", "a", 1] }))[1]).toBeInstanceOf(Error);
  expect(HasKey(ctx, input({ key: "k", value: { k: null } }))[1]).toEqual({ where: "value", expected: "has key k", actual: true });
  expect(HasKey(ctx, input({ key: "toString", value: {} }))[0]).toBe(-1);
  expect(CountExceeds(ctx, input({ value: ["x"], max: 1 }))[0]).toBe(-1);
  expect(CountExceeds(ctx, input({ value: { a: 0 }, max: 0 }))[0]).toBe(1);
  expect(MatchesPattern(ctx, input({ value: "A2", pattern: "^A[0-9]$" }))).toEqual([1, "A2"]);
  expect(MatchesPattern(ctx, input({ value: "", pattern: "[" }))[1]).toBeInstanceOf(Error);
});

it("invokes Each in order and stops at the first failed item", async () => {
  const seen: unknown[] = [];
  const callback = async (child: Context, specs: Specs) => {
    expect(child.get("outer")).toBeUndefined();
    seen.push(arg(child, specs, "item"));
    if (seen.length === 2) throw new Error("stopped");
  };
  ctx.set("outer", 1);
  await expect(Each(ctx, input({ items: [1, 2, 3], do: callback }))).rejects.toThrow("Each[1]");
  expect(seen).toEqual([1, 2]);
});

it("accepts disabled delivery and still validates templates", async () => {
  vi.stubEnv("SMTP_HOST", "");
  const args = { to: "test@example.org", token: "s", subject: "test", "link-path": "/verify", body: "{{.link}}" };
  await SendAccountMail(ctx, [...input(args), new OutSpec({ name: "accepted", path: ["sent"] })]);
  expect(ctx.get("sent")).toBe(true);
  await SendSecurityNotice(ctx, input({ ...args, body: "{{.detail}}" }));
  await expect(SendTemplateEmail(ctx, input({ ...args, "template-name": "{{" }))).rejects.toThrow("template");
});

it("denies uninitialized policy and honors explicit disable", () => {
  vi.stubEnv("DISABLE_AUTHZ", "");
  expect(Check(ctx, [])[0]).toBe(-1);
  vi.stubEnv("DISABLE_AUTHZ", "1");
  expect(Check(ctx, [])[0]).toBe(1);
});

it.skipIf(spawnSync("opa", ["version"]).status !== 0)("checks claims and owners through OPA", () => {
  vi.stubEnv("DISABLE_AUTHZ", "");
  const path = join(mkdtempSync(join(tmpdir(), "policy-ts-")), "authz.rego");
  writeFileSync(path, "package authz\nimport rego.v1\nallow if { input.claims.id == data.owners.post[input.resource_id] }\n");
  init(path, null);
  const args = { action: "view", resource: "post", "resource-id": "1", owners: { post: { "1": "x" } } };
  expect(Check(ctx, input({ ...args, claim: { id: "x" } }))).toEqual([1, null]);
  expect(Check(ctx, input({ ...args, claim: { id: "y" } }))[0]).toBe(-1);
});
