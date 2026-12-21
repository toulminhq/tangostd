import { arg, FuncKind, optArg, specsSet, type Context, type Registry, type Specs } from "tangine";
import slugify from "slugify";
import sanitizeHtml from "sanitize-html";
import { tInt64, tString } from "../internal/check.js";

/**
 * GenerateSlug reads text and writes slug (lower case, hyphen separated,
 * via slugify in strict mode; Go uses gosimple/slug).
 */
export function GenerateSlug(ctx: Context, specs: Specs): void {
  const text = arg(ctx, specs, "text", tString);
  specsSet(specs, ctx, "slug", slugify(text, { lower: true, strict: true, trim: true }));
}

/**
 * SanitizeHTML reads html and writes sanitized: scripts, event handlers and
 * unsafe attributes are removed (sanitize-html defaults; Go uses
 * bluemonday.UGCPolicy).
 */
export function SanitizeHTML(ctx: Context, specs: Specs): void {
  const html = arg(ctx, specs, "html", tString);
  specsSet(specs, ctx, "sanitized", sanitizeHtml(html));
}

/**
 * TruncateText reads text, max-length (runes) and the optional suffix
 * (default "...") and writes truncated. Text of at most max-length code
 * points is written unchanged; longer text is cut to max-length code points
 * and suffix is appended. A negative max-length is an error.
 */
export function TruncateText(ctx: Context, specs: Specs): void {
  const text = arg(ctx, specs, "text", tString);
  const maxLength = arg(ctx, specs, "max-length", tInt64);
  if (maxLength < 0) throw new Error(`text: max-length must not be negative, got ${maxLength}`);
  let suffix = optArg(ctx, specs, "suffix", tString) ?? "";
  if (suffix === "") suffix = "...";
  const runes = [...text];
  if (runes.length <= maxLength) {
    specsSet(specs, ctx, "truncated", text);
    return;
  }
  specsSet(specs, ctx, "truncated", runes.slice(0, maxLength).join("") + suffix);
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  GenerateSlug: { fn: GenerateSlug, kind: FuncKind.Do, usage: `
in:
  text: string
out:
  slug: string
` },
  SanitizeHTML: { fn: SanitizeHTML, kind: FuncKind.Do, usage: `
in:
  html: string
out:
  sanitized: string
` },
  TruncateText: { fn: TruncateText, kind: FuncKind.Do, usage: `
in:
  text: string
  max-length: int64
  suffix: string
out:
  truncated: string
` },
};
