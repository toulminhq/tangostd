import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, InSpec } from "toulmin";
import { Funcs, Response, ServiceError, newError, withDetails, wrap } from "../../src/errors/index.js";

const dir = fileURLToPath(new URL("../../src/errors", import.meta.url));

function thrown(f: () => unknown): unknown {
  try { f(); } catch (e) { return e; }
  return undefined;
}

describe("errors", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("Response", () => {
    const ctx = newContext();
    const err = thrown(() => Response(ctx, [new InSpec({ name: "code", value: 403 }), new InSpec({ name: "message", value: "exam_close" })]));
    expect(err).toBeInstanceOf(ServiceError);
    expect((err as ServiceError).status).toBe(403);
    expect((err as ServiceError).message).toBe("exam_close");
    const missing = thrown(() => Response(ctx, []));
    expect(missing).toBeInstanceOf(Error);
    expect(missing).not.toBeInstanceOf(ServiceError);
    const noMessage = thrown(() => Response(ctx, [new InSpec({ name: "code", value: 400 })]));
    expect((noMessage as Error).message).not.toBe("");
  });

  it("ServiceError.unwrap", () => {
    const root = new Error("root cause");
    expect(new ServiceError(0, "", "", root).unwrap()).toBe(root);
    expect(new ServiceError().unwrap()).toBeNull();
  });

  it("newError populates fields", () => {
    const e = newError(402, "credit_insufficient", "Insufficient credits");
    expect([e.status, e.code, e.message]).toEqual([402, "credit_insufficient", "Insufficient credits"]);
    expect(e.cause).toBeNull();
    expect(e.details).toBeNull();
  });

  it("withDetails attaches and is null-safe", () => {
    const e = withDetails(newError(400, "bad_request", "Bad request"), { email: ["required"] });
    expect(e!.details!.email).toBeDefined();
    expect(withDetails(null, { x: 1 })).toBeNull();
  });

  it("wrap preserves cause", () => {
    const root = new Error("root cause");
    expect(wrap(500, "internal_error", "Internal error", root).unwrap()).toBe(root);
  });
});
