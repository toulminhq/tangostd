import { createTransport } from "nodemailer";
import { arg, FuncKind, optArg, type Context, type Registry, type Specs } from "toulmin";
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
  checkLine(from);
  checkLine(to);
  const msg = `From: ${from}\r\nTo: ${to}\r\nSubject: ${bEncode(subject)}\r\n\r\n${body}`;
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

/** Funcs lists the functions TANGO documents may call from this package. */
export const Funcs: Registry = {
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
