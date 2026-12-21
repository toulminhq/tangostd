import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { createServer, type AddressInfo, type Server } from "node:net";
import { newContext, registryCheck, InSpec, type Specs } from "tangine";
import { Funcs, SendEmail, bEncode } from "../../src/mail/index.js";

const dir = fileURLToPath(new URL("../../src/mail", import.meta.url));
const in_ = (name: string, value: unknown) => new InSpec({ name, value });

async function thrown(f: () => unknown): Promise<unknown> {
  try { await f(); } catch (e) { return e; }
  return undefined;
}

/**
 * serveFakeSMTP accepts one SMTP session on 127.0.0.1 (advertises only AUTH
 * PLAIN, so no STARTTLS), answers each command with success, and resolves
 * got with the DATA lines when the client quits or hangs up.
 */
async function serveFakeSMTP(): Promise<{ host: string; port: number; got: Promise<string>; close: () => void }> {
  let resolveGot!: (s: string) => void;
  const got = new Promise<string>((r) => { resolveGot = r; });
  const srv: Server = createServer((conn) => {
    let data = "";
    let buf = "";
    let inData = false;
    conn.write("220 fake\r\n");
    conn.on("close", () => resolveGot(data));
    conn.on("data", (chunk) => {
      buf += chunk.toString("utf8");
      let i: number;
      while ((i = buf.indexOf("\r\n")) >= 0) {
        const line = buf.slice(0, i);
        buf = buf.slice(i + 2);
        if (inData) {
          if (line === ".") { inData = false; conn.write("250 ok\r\n"); } else data += line + "\n";
          continue;
        }
        const cmd = line.split(" ")[0].toUpperCase();
        if (cmd === "QUIT") { conn.end("221 bye\r\n"); resolveGot(data); return; }
        if (cmd === "EHLO") conn.write("250-fake\r\n250 AUTH PLAIN\r\n");
        else if (cmd === "AUTH") conn.write("235 ok\r\n");
        else if (cmd === "DATA") { inData = true; conn.write("354 go\r\n"); }
        else conn.write("250 ok\r\n");
      }
    });
  });
  await new Promise<void>((r) => srv.listen(0, "127.0.0.1", r));
  return { host: "127.0.0.1", port: (srv.address() as AddressInfo).port, got, close: () => srv.close() };
}

describe("mail", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("SendEmail", async () => {
    const smtp = await serveFakeSMTP();
    try {
      const ctx = newContext();
      const all: Specs = [in_("host", smtp.host), in_("port", smtp.port), in_("username", "u"), in_("password", "p"),
        in_("from", "a@x.test"), in_("to", "b@x.test"), in_("subject", "Hi"), in_("body", "plain body")];
      await SendEmail(ctx, all);
      const msg = await smtp.got;
      expect(msg).toContain("Subject: Hi");
      expect(msg).toContain("plain body");
      for (let i = 0; i < all.length; i++) {
        const name = (all[i] as InSpec).name;
        const specs = [...all.slice(0, i), ...all.slice(i + 1), in_(name, 1.5)];
        expect(await thrown(() => SendEmail(ctx, specs)), `bad ${name}`).toBeInstanceOf(Error);
      }
    } finally { smtp.close(); }
    const probe = createServer();
    await new Promise<void>((r) => probe.listen(0, "127.0.0.1", r));
    const closed = (probe.address() as AddressInfo).port;
    await new Promise<void>((r) => probe.close(() => r()));
    const specs: Specs = [in_("host", "127.0.0.1"), in_("port", closed), in_("from", "a@x.test"), in_("to", "b@x.test"),
      in_("subject", "Hi"), in_("body", "b")];
    expect(await thrown(() => SendEmail(newContext(), specs))).toBeInstanceOf(Error);
  });

  // Go TestHeaderInjection, SendEmail half (SendTemplateEmail is not ported).
  it("header injection", async () => {
    const evil = "Hi\r\nBcc: victim@evil.test";
    const smtp = await serveFakeSMTP();
    try {
      const base: Specs = [in_("host", smtp.host), in_("port", smtp.port), in_("from", "a@x.test"), in_("body", "b")];
      await SendEmail(newContext(), [...base, in_("to", "b@x.test"), in_("subject", evil)]);
      const msg = await smtp.got;
      expect(msg).not.toContain("\nBcc:");
      expect(msg.startsWith("Bcc:")).toBe(false);
      expect(msg).toContain("Subject: =?utf-8?b?");
      expect(await thrown(() => SendEmail(newContext(), [...base, in_("to", "b@x.test\r\nBcc: victim@evil.test"), in_("subject", "Hi")]))).toBeInstanceOf(Error);
    } finally { smtp.close(); }
  });

  it("bEncode", () => {
    expect(bEncode("Hi\tthere")).toBe("Hi\tthere");
    expect(bEncode("안녕")).toBe("=?utf-8?b?7JWI64WV?=");
    // 16 three-byte runes = 48 bytes: 15 runes (45 bytes) in the first word.
    const long = "가".repeat(16);
    const words = bEncode(long).split(" ");
    expect(words).toHaveLength(2);
    expect(Buffer.from(words[0].slice(10, -2), "base64").toString("utf8")).toBe("가".repeat(15));
    expect(Buffer.from(words[1].slice(10, -2), "base64").toString("utf8")).toBe("가");
  });
});
