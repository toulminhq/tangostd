import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { registryCheck } from "toulmin";
import { Funcs, type Cursor, type Page } from "../../src/pagination/index.js";

describe("pagination", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, fileURLToPath(new URL("../../src/pagination", import.meta.url)))).not.toThrow();
  });

  it("JSON field names match the Go struct tags", () => {
    const p: Page<number> = { items: [1], total: 1 };
    const c: Cursor<string> = { items: ["a"], next_cursor: "n", has_next: true };
    expect(JSON.parse(JSON.stringify(p))).toEqual({ items: [1], total: 1 });
    expect(Object.keys(JSON.parse(JSON.stringify(c)))).toEqual(["items", "next_cursor", "has_next"]);
  });
});
