// User-Agent parsing helpers for Describe. Not re-exported from the package entry point.

/**
 * browserOf names the browser in ua. Order matters: Edge, Opera and Samsung
 * Internet UAs also contain "Chrome/", and Chrome's contains "Safari/".
 */
export function browserOf(ua: string): string {
  const has = (s: string) => ua.includes(s);
  if (ua === "") return "";
  if (has("Edg/") || has("EdgA/") || has("EdgiOS/")) return "Edge";
  if (has("OPR/") || has("Opera")) return "Opera";
  if (has("SamsungBrowser/")) return "Samsung Internet";
  if (has("Firefox/") || has("FxiOS/")) return "Firefox";
  if (has("CriOS/") || has("Chrome/") || has("Chromium/")) return "Chrome";
  if (has("Safari/") && (has("Version/") || has("Mobile/"))) return "Safari";
  if (ua.startsWith("curl/")) return "curl";
  if (ua.startsWith("hurl/")) return "Hurl";
  return "";
}

/**
 * osOf names the operating system in ua. iOS is checked before macOS because
 * iPad UAs may also say "Mac OS X".
 */
export function osOf(ua: string): string {
  const has = (s: string) => ua.includes(s);
  if (ua === "") return "";
  if (has("Windows")) return "Windows";
  if (has("iPhone") || has("iPad") || has("iPod")) return "iOS";
  if (has("Android")) return "Android";
  if (has("CrOS")) return "ChromeOS";
  if (has("Macintosh") || has("Mac OS X")) return "macOS";
  if (has("Linux")) return "Linux";
  return "";
}

/** deviceOf classifies the device: tablet, mobile, desktop when the OS is known, otherwise "". */
export function deviceOf(ua: string, os: string): string {
  const has = (s: string) => ua.includes(s);
  if (has("iPad") || has("Tablet") || (has("Android") && !has("Mobile"))) return "tablet";
  if (has("iPhone") || has("iPod") || has("Mobile")) return "mobile";
  if (os !== "") return "desktop";
  return "";
}

/** truncateUTF8 cuts s to at most max UTF-8 bytes without splitting a character. */
export function truncateUTF8(s: string, max: number): string {
  const b = Buffer.from(s, "utf8");
  if (b.length <= max) return s;
  let end = max;
  // Back up to the start of the character that does not fit (skip continuation bytes 10xxxxxx).
  while (end > 0 && (b[end] & 0xc0) === 0x80) end--;
  return b.subarray(0, end).toString("utf8");
}

