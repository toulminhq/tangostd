// Test helpers (Go: test_*_test.go): a fake Google, statusOf, validInfo and validate.
import { newContext, InSpec, OutSpec } from "toulmin";
import { ServiceError } from "../../src/errors/index.js";
import { ValidateClaims, init } from "../../src/google/index.js";

export const testClientID = "test-client.apps.googleusercontent.com";

/**
 * fakeGoogle injects a fetch that answers every request with status and body
 * in process and returns the requests it received (Go: fakeGoogle with a
 * roundTripFunc transport). The caller resets it with init(null).
 */
export function fakeGoogle(status: number, body: string): Request[] {
  const seen: Request[] = [];
  init(async (input, initArg) => {
    seen.push(new Request(input as URL, initArg));
    return new Response(body, { status });
  });
  return seen;
}

/** downGoogle injects a fetch whose transport always fails. */
export function downGoogle(): void {
  init(async () => {
    throw new Error("down");
  });
}

/** statusOf returns the ServiceError status of err, or 0. */
export function statusOf(err: unknown): number {
  return err instanceof ServiceError ? err.status : 0;
}

/** caught runs f and returns what it threw (undefined when nothing). */
export async function caught(f: () => unknown): Promise<unknown> {
  try {
    await f();
  } catch (e) {
    return e;
  }
  return undefined;
}

/** validInfo returns a tokeninfo map that passes every check. */
export function validInfo(): Record<string, unknown> {
  return {
    "iss": "https://accounts.google.com",
    "aud": testClientID,
    "sub": "1234567890",
    "email": "Person@Gmail.com",
    "email-verified": "true",
    "exp": String(Math.floor(Date.now() / 1000) + 3600),
    "name": "홍길동",
  };
}

/** validate calls ValidateClaims and returns the google output and what it threw. */
export function validate(info: Record<string, unknown>): [Record<string, unknown> | undefined, unknown] {
  const ctx = newContext();
  let err: unknown;
  try {
    ValidateClaims(ctx, [
      new InSpec({ name: "tokeninfo", value: info }),
      new InSpec({ name: "client-id-env", value: "TANGOSTD_GOOGLE_TEST_CLIENT_ID" }),
      new OutSpec({ name: "google", path: ["g"] }),
    ]);
  } catch (e) {
    err = e;
  }
  return [ctx.get("g") as Record<string, unknown> | undefined, err];
}
