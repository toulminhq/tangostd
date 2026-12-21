import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { InSpec, OutSpec, newContext, registryCheck, type Specs } from "tangine";
import { Funcs, GenerateSlug, SanitizeHTML, TruncateText } from "../../src/text/index.js";

describe("text", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, fileURLToPath(new URL("../../src/text", import.meta.url)))).not.toThrow();
  });

  it("GenerateSlug", () => {
    const ctx = newContext();
    GenerateSlug(ctx, [new InSpec({ name: "text", value: "Hello World" }), new OutSpec({ name: "slug", path: ["s"] })]);
    expect(ctx.get("s")).toBe("hello-world");
    expect(() => GenerateSlug(ctx, [])).toThrow();
  });

  it("SanitizeHTML", () => {
    const ctx = newContext();
    SanitizeHTML(ctx, [
      new InSpec({ name: "html", value: `<p onclick="x()">hi</p><script>evil()</script>` }),
      new OutSpec({ name: "sanitized", path: ["h"] }),
    ]);
    expect(ctx.get("h")).toBe("<p>hi</p>");
    expect(() => SanitizeHTML(ctx, [])).toThrow();
  });

  it("TruncateText", () => {
    const out = new OutSpec({ name: "truncated", path: ["t"] });
    const ok: [string, number, unknown, string][] = [
      ["긴 문장입니다", 3, null, "긴 문..."],
      ["긴 문장입니다", 3, "…", "긴 문…"],
      ["짧다", 5, null, "짧다"],
    ];
    for (const [text, max, suffix, want] of ok) {
      const ctx = newContext();
      const s: Specs = [new InSpec({ name: "text", value: text }), new InSpec({ name: "max-length", value: max }), out];
      if (suffix !== null) s.push(new InSpec({ name: "suffix", value: suffix }));
      TruncateText(ctx, s);
      expect(ctx.get("t")).toBe(want);
    }
    const text = new InSpec({ name: "text", value: "abc" });
    const max = new InSpec({ name: "max-length", value: 1 });
    const bad: Specs[] = [
      [],
      [text],
      [text, new InSpec({ name: "max-length", value: -1 })],
      [text, max, new InSpec({ name: "suffix", value: 1 })],
    ];
    bad.forEach((s, i) => expect(() => TruncateText(newContext(), s), `case ${i}`).toThrow());
  });
});
