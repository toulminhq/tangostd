// goSprint renders a value the way Go's fmt.Sprintf("%v", v) does for the
// values a TANGDOWN document can carry. Internal: not exported.
import { isPlainObject } from "./check.js";

function pad(n: number, w = 2): string {
  return String(n).padStart(w, "0");
}

/** formatFloat mirrors Go's %v (strconv 'g', shortest) for a non-integer float64. */
export function formatFloat(x: number): string {
  if (Number.isNaN(x)) return "NaN";
  if (x === Infinity) return "+Inf";
  if (x === -Infinity) return "-Inf";
  if (x === 0) return Object.is(x, -0) ? "-0" : "0";
  const [mant, expStr] = x.toExponential().split("e");
  const exp = Number(expStr);
  if (exp < -4 || exp >= 21) {
    const sign = exp < 0 ? "-" : "+";
    return `${mant}e${sign}${pad(Math.abs(exp))}`;
  }
  return String(x);
}

function formatTime(d: Date): string {
  const frac = d.getUTCMilliseconds() ? "." + pad(d.getUTCMilliseconds(), 3).replace(/0+$/, "") : "";
  return `${d.getUTCFullYear()}-${pad(d.getUTCMonth() + 1)}-${pad(d.getUTCDate())} ` +
    `${pad(d.getUTCHours())}:${pad(d.getUTCMinutes())}:${pad(d.getUTCSeconds())}${frac} +0000 UTC`;
}

export function goSprint(v: unknown): string {
  if (v === null || v === undefined) return "<nil>";
  switch (typeof v) {
    case "string": return v;
    case "boolean": return v ? "true" : "false";
    case "bigint": return v.toString();
    case "number": return Number.isInteger(v) && Math.abs(v) < 1e21 ? String(v) : formatFloat(v);
    case "function": return "<func>";
    default: break;
  }
  if (v instanceof Date) return formatTime(v);
  if (v instanceof Uint8Array) return "[" + Array.from(v).join(" ") + "]";
  if (Array.isArray(v)) return "[" + v.map(goSprint).join(" ") + "]";
  if (v instanceof Error) return v.message;
  if (isPlainObject(v)) {
    const keys = Object.keys(v).sort();
    return "map[" + keys.map((k) => `${k}:${goSprint(v[k])}`).join(" ") + "]";
  }
  const o = v as { toString?: () => string };
  if (typeof o.toString === "function" && o.toString !== Object.prototype.toString) return o.toString();
  return "{" + Object.values(v as object).map(goSprint).join(" ") + "}";
}
