/** maxBase64Len is the most bytes one "=?utf-8?b?...?=" word carries (75-char word limit). */
const maxBase64Len = 45;

/** needsEncoding reports whether s holds anything but printable ASCII and tab. */
function needsEncoding(s: string): boolean {
  for (let i = 0; i < s.length; i++) {
    const c = s.charCodeAt(i);
    if ((c < 0x20 || c > 0x7e) && c !== 0x09) return true;
  }
  return false;
}

/** runeLen returns the UTF-8 length of the sequence starting with lead byte b. */
function runeLen(b: number): number {
  if (b < 0x80) return 1;
  if (b >= 0xf0) return 4;
  if (b >= 0xe0) return 3;
  return 2;
}

/**
 * bEncode is Go mime.BEncoding.Encode("utf-8", s): s unchanged when it is
 * printable ASCII (and tab), else RFC 2047 "=?utf-8?b?...?=" words of at most
 * 45 bytes each, split on character boundaries and separated by spaces.
 */
export function bEncode(s: string): string {
  if (!needsEncoding(s)) return s;
  const bytes = new TextEncoder().encode(s);
  const words: string[] = [];
  let start = 0;
  let i = 0;
  while (i < bytes.length) {
    const n = Math.min(runeLen(bytes[i]), bytes.length - i);
    if (i + n - start > maxBase64Len) {
      words.push(Buffer.from(bytes.subarray(start, i)).toString("base64"));
      start = i;
    }
    i += n;
  }
  words.push(Buffer.from(bytes.subarray(start)).toString("base64"));
  return words.map((w) => `=?utf-8?b?${w}?=`).join(" ");
}
