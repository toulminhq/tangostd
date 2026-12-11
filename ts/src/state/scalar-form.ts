/**
 * scalarForm returns the comparison form of v: a string as is; a bigint in
 * base 10; a number in plain decimal without exponent (Go FormatFloat 'f', -1). So 5 and "5" both give "5", while "05", "5.0" and "5e0"
 * keep their own text and stay different. null, undefined and any other
 * type give ok=false.
 */
export function scalarForm(v: unknown): [string, boolean] {
  if (typeof v === "string") return [v, true];
  if (typeof v === "bigint") return [v.toString(10), true];
  if (typeof v === "number") return [plainDecimal(v), true];
  return ["", false];
}

/** plainDecimal mirrors Go strconv.FormatFloat(x, 'f', -1, 64). */
function plainDecimal(x: number): string {
  if (Number.isNaN(x)) return "NaN";
  if (x === Infinity) return "+Inf";
  if (x === -Infinity) return "-Inf";
  const s = String(x);
  const m = /^(-?)(\d)(?:\.(\d+))?e([+-]\d+)$/.exec(s);
  if (!m) return s;
  const [, sign, head, tail = "", expText] = m;
  const exp = Number(expText);
  const digits = head + tail;
  if (exp < 0) return sign + "0." + "0".repeat(-exp - 1) + digits;
  const point = 1 + exp;
  if (digits.length <= point) return sign + digits + "0".repeat(point - digits.length);
  return sign + digits.slice(0, point) + "." + digits.slice(point);
}
