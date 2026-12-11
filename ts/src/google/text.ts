/** goSpace is Go's unicode.IsSpace set (JS trim() also strips U+FEFF and keeps U+0085). */
const goSpace = "[\\t\\n\\v\\f\\r \\u0085\\u00A0\\u1680\\u2000-\\u200A\\u2028\\u2029\\u202F\\u205F\\u3000]";
const goTrimRe = new RegExp(`^${goSpace}+|${goSpace}+$`, "g");

/** goTrimSpace is Go's strings.TrimSpace. */
export function goTrimSpace(s: string): string {
  return s.replace(goTrimRe, "");
}
