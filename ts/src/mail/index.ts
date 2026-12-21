import { createTransport } from "nodemailer";
import { specsSet, arg, FuncKind, optArg, type Context, type Registry, type Specs } from "tangine";
import { tInt64, tString } from "../internal/check.js";
import { bEncode } from "./b-encode.js";

export { bEncode } from "./b-encode.js";

/** checkLine refuses a CR or LF in an address (Go net/smtp validateLine). */
function checkLine(line: string): void {
  if (/[\r\n]/.test(line)) throw new Error("smtp: A line must not contain CR or LF");
}

/**
 * SendEmail is a do: it sends a plain-text email through the SMTP server
 * host:port, authenticating with username and password when given. Inputs:
 * host, port (int64), username and password (optional, "" when absent),
 * from, to, subject, body. The subject is RFC 2047 B-encoded when it holds
 * anything but printable ASCII, so a CR/LF in it cannot add a header; to and
 * from are refused when they hold CR/LF. It has no outputs; a missing or
 * mistyped input or an SMTP failure is thrown.
 */
export async function SendEmail(ctx: Context, specs: Specs): Promise<void> {
  const host = arg(ctx, specs, "host", tString);
  const port = arg(ctx, specs, "port", tInt64);
  const username = optArg(ctx, specs, "username", tString) ?? "";
  const password = optArg(ctx, specs, "password", tString) ?? "";
  const from = arg(ctx, specs, "from", tString);
  const to = arg(ctx, specs, "to", tString);
  const subject = arg(ctx, specs, "subject", tString);
  const body = arg(ctx, specs, "body", tString);
  await send(host, port, username, password, from, to, subject, body);
}

async function send(host: string, port: number, username: string, password: string, from: string,
  to: string, subject: string, body: string, html = false): Promise<void> {
  const headers = html ? 'MIME-Version: 1.0\\r\\nContent-Type: text/html; charset="UTF-8"\\r\\n' : "";
  checkLine(from);
  checkLine(to);
  const msg = `From: ${from}\r\nTo: ${to}\r\nSubject: ${bEncode(subject)}\r\n${headers}\r\n${body}`;
  const transport = createTransport({
    host, port, secure: false,
    auth: username !== "" || password !== "" ? { user: username, pass: password } : undefined,
  });
  try {
    await transport.sendMail({ envelope: { from, to: [to] }, raw: msg });
  } finally {
    transport.close();
  }
}

// Support field substitution, rejecting unrecognized Go template actions.
function render(source: string, data: unknown, html = false): string {
  const parts = source.split(/({{[^{}]*}})/);
  return parts.map((part, i) => {
    if (!(i % 2)) {
      if (part.includes("{{")) throw new Error("invalid template");
      return part;
    }
    const field = /^{{\s*\.(\w+(?:\.\w+)*)?\s*}}$/.exec(part);
    if (!field) throw new Error("unsupported template action");
    let value = data;
    for (const key of field[1]?.split(".") ?? []) {
      if (value != null && typeof value !== "object") throw new Error("invalid template field " + key);
      value = value != null && Object.hasOwn(value, key) ? (value as Record<string, unknown>)[key] : undefined;
    }
    const text = String(value ?? (html ? "" : "<no value>"));
    if (!html) return text;
    const prefix = parts.slice(0, i).join("");
    if (prefix.lastIndexOf("<") > prefix.lastIndexOf(">") || /<(script|style)\b/i.test(prefix)) {
      throw new Error("HTML substitution outside text content is unsupported");
    }
    return text.replaceAll("&", "&amp;").replaceAll("<", "&lt;").replaceAll(">", "&gt;")
      .replaceAll('"', "&#34;").replaceAll("'", "&#39;");
  }).join("");
}

async function deliver(to: string, from: string, subject: string, body: string, html = false): Promise<void> {
  const host = process.env.SMTP_HOST?.trim();
  const port = Number(process.env.SMTP_PORT);
  if (!host) throw new Error("SMTP_HOST is required");
  await send(host, Number.isInteger(port) && port > 0 ? port : 587, process.env.SMTP_USERNAME ?? "",
    process.env.SMTP_PASSWORD ?? "", from, to, subject, body, html);
}

export async function SendTemplateEmail(ctx: Context, specs: Specs): Promise<void> {
  const to = arg(ctx, specs, "to", tString);
  const subject = arg(ctx, specs, "subject", tString);
  const source = arg(ctx, specs, "template-name", tString);
  await deliver(to, process.env.SMTP_FROM ?? "", subject, render(source, optArg(ctx, specs, "data"), true), true);
}

async function notice(ctx: Context, specs: Specs, account: boolean): Promise<void> {
  const optional = (name: string) => optArg(ctx, specs, name, tString) ?? "";
  const to = optional("to");
  const subject = arg(ctx, specs, "subject", tString);
  const source = arg(ctx, specs, "body", tString);
  const defaultFrom = optional("default-from"), defaultBase = optional("default-base-url");
  const from = process.env.MAIL_FROM?.trim() || defaultFrom;
  const base = (process.env.APP_BASE_URL?.trim().replace(/\/+$/, "") || defaultBase).replace(/\/+$/, "");
  const kind = optional(account ? "purpose" : "kind");
  const token = account ? optional("token") : "";
  const link = account ? base + arg(ctx, specs, "link-path", tString) + "?" + new URLSearchParams({ token }) : "";
  const body = render(source, account ? { link, token } : { base, detail: optional("detail") });
  if (!to || (account && !token)) return;
  if (!process.env.SMTP_HOST?.trim()) {
    console.info("mail delivery disabled: SMTP_HOST is not set", { kind });
    return;
  }
  try { await deliver(to, from, subject, body); }
  catch { console.error("mail delivery failed", { kind }); }
}

export async function SendAccountMail(ctx: Context, specs: Specs): Promise<void> {
  await notice(ctx, specs, true);
  specsSet(specs, ctx, "accepted", true);
}

export async function SendSecurityNotice(ctx: Context, specs: Specs): Promise<void> {
  await notice(ctx, specs, false);
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  SendSecurityNotice: { fn: SendSecurityNotice, kind: FuncKind.Do, usage: `
in:
  to: string
  subject: string
  body: string
  detail: string
  kind: string
  default-from: string
  default-base-url: string
` },
  SendAccountMail: { fn: SendAccountMail, kind: FuncKind.Do, usage: `
in:
  to: string
  token: string
  subject: string
  link-path: string
  body: string
  purpose: string
  default-from: string
  default-base-url: string
out:
  accepted: bool
` },
  SendTemplateEmail: { fn: SendTemplateEmail, kind: FuncKind.Do, usage: `
in:
  to: string
  subject: string
  template-name: string
  data: any
` },
  SendEmail: { fn: SendEmail, kind: FuncKind.Do, usage: `
in:
  host: string
  port: int64
  username: string
  password: string
  from: string
  to: string
  subject: string
  body: string
` },
};
