import { FuncKind, optArg, specsSet, type Context, type Registry, type Specs } from "tangine";
import { tString } from "../internal/check.js";
import { browserOf, deviceOf, osOf, truncateUTF8 } from "./ua.js";

/**
 * Describe describes the requesting client for session and security-activity
 * records. Inputs ip and user-agent are optional (missing means ""). It
 * writes info, an object with keys
 *
 *   ip          — at most 45 bytes
 *   user-agent  — trimmed, at most 512 bytes (cut on a UTF-8 boundary)
 *   browser     — Chrome, Edge, Firefox, Safari, Opera, Samsung Internet, curl, Hurl, or ""
 *   os          — Windows, macOS, iOS, Android, ChromeOS, Linux, or ""
 *   device-type — desktop, mobile, tablet, or ""
 *
 * It only recognises common browsers and systems and does no GeoIP.
 */
export function Describe(ctx: Context, specs: Specs): void {
  const ip = optArg(ctx, specs, "ip", tString) ?? "";
  const ua = truncateUTF8((optArg(ctx, specs, "user-agent", tString) ?? "").trim(), 512);
  const os = osOf(ua);
  specsSet(specs, ctx, "info", {
    ip: truncateUTF8(ip, 45),
    "user-agent": ua,
    browser: browserOf(ua),
    os,
    "device-type": deviceOf(ua, os),
  });
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  Describe: {
    fn: Describe,
    kind: FuncKind.Do,
    usage: `
in:
  ip: string
  user-agent: string
out:
  info: map[string]any
`,
  },
};
