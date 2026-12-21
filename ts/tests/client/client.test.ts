import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, InSpec, OutSpec } from "tangine";
import { Describe, Funcs } from "../../src/client/index.js";
import { browserOf, deviceOf, osOf, truncateUTF8 } from "../../src/client/ua.js";

const dir = fileURLToPath(new URL("../../src/client", import.meta.url));

/** uaSamples are real-world User-Agents with the expected browser, OS and device type. */
const uaSamples: { ua: string; browser: string; os: string; device: string }[] = [
  ["Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "Windows", "desktop"],
  ["Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 Edg/131.0.0.0", "Edge", "Windows", "desktop"],
  ["Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Safari/605.1.15", "Safari", "macOS", "desktop"],
  ["Mozilla/5.0 (X11; Linux x86_64; rv:133.0) Gecko/20100101 Firefox/133.0", "Firefox", "Linux", "desktop"],
  ["Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Mobile/15E148 Safari/604.1", "Safari", "iOS", "mobile"],
  ["Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) CriOS/131.0.6778.73 Mobile/15E148 Safari/604.1", "Chrome", "iOS", "mobile"],
  ["Mozilla/5.0 (iPad; CPU OS 17_0 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/17.0 Mobile/15E148 Safari/604.1", "Safari", "iOS", "tablet"],
  ["Mozilla/5.0 (Linux; Android 14; SM-S928N) AppleWebKit/537.36 (KHTML, like Gecko) SamsungBrowser/26.0 Chrome/122.0.0.0 Mobile Safari/537.36", "Samsung Internet", "Android", "mobile"],
  ["Mozilla/5.0 (Linux; Android 13; SM-X710) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "Android", "tablet"],
  ["Mozilla/5.0 (X11; CrOS x86_64 14541.0.0) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", "Chrome", "ChromeOS", "desktop"],
  ["Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 OPR/115.0.0.0", "Opera", "Windows", "desktop"],
  ["hurl/6.0.0", "Hurl", "", ""],
  ["curl/8.5.0", "curl", "", ""],
  ["", "", "", ""],
  ["something-unknown", "", "", ""],
].map(([ua, browser, os, device]) => ({ ua, browser, os, device }));

describe("client", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("browserOf", () => {
    for (const c of uaSamples) expect(browserOf(c.ua), c.ua).toBe(c.browser);
  });

  it("osOf", () => {
    for (const c of uaSamples) expect(osOf(c.ua), c.ua).toBe(c.os);
  });

  it("deviceOf", () => {
    for (const c of uaSamples) expect(deviceOf(c.ua, c.os), c.ua).toBe(c.device);
  });

  it("truncateUTF8", () => {
    expect(truncateUTF8("abc", 5)).toBe("abc");
    expect(truncateUTF8("abcdef", 3)).toBe("abc");
    const long = "가".repeat(300); // 900 bytes, 3 per character
    const got = truncateUTF8(long, 512);
    expect(Buffer.byteLength(got)).toBe(510);
    expect(long.startsWith(got)).toBe(true);
  });

  it("Describe", () => {
    const ctx = newContext();
    ctx.set("client", { ip: "1".repeat(60), "user-agent": "  " + uaSamples[4].ua + " " });
    const out = new OutSpec({ name: "info", path: ["session", "client"] });
    Describe(ctx, [
      new InSpec({ name: "ip", path: ["client", "ip"] }),
      new InSpec({ name: "user-agent", path: ["client", "user-agent"] }),
      out,
    ]);
    let info = (ctx.get("session") as Record<string, Record<string, unknown>>)["client"];
    expect((info["ip"] as string).length).toBe(45);
    expect(info).toMatchObject({ "user-agent": uaSamples[4].ua, browser: "Safari", os: "iOS", "device-type": "mobile" });
    Describe(ctx, [out]);
    info = (ctx.get("session") as Record<string, Record<string, unknown>>)["client"];
    expect(info).toMatchObject({ ip: "", browser: "", "device-type": "" });
    expect(() => Describe(ctx, [new InSpec({ name: "ip", value: 1 })])).toThrow();
    expect(() => Describe(ctx, [new InSpec({ name: "user-agent", value: 1 })])).toThrow();
  });
});
