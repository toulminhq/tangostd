import { InSpec, newContext, arg, FuncKind, specsGet, type Context, type Registry, type Specs } from "tangine";
import { decide, judge } from "./judge.js";

export function IsEmpty(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is empty", "", false);
}

export function IsNotEmpty(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is not empty", "", false);
}

export function Equals(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "equals", "target", false);
}

export function NotEquals(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "equals", "target", true);
}

export function EqualsIgnoreCase(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "equals ignoring case", "target", false);
}

export function NotEqualsIgnoreCase(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "equals ignoring case", "target", true);
}

export function IsIn(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is in", "list", false);
}

export function IsNotIn(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is in", "list", true);
}

export function IsGreaterThan(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is greater than", "target", false);
}

export function IsNotGreaterThan(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is greater than", "target", true);
}

export function IsLessThan(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is less than", "target", false);
}

export function IsNotLessThan(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is less than", "target", true);
}

export function IsAtLeast(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is at least", "target", false);
}

export function IsNotAtLeast(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is at least", "target", true);
}

export function IsAtMost(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is at most", "target", false);
}

export function IsNotAtMost(ctx: Context, specs: Specs): [number, unknown] {
  return judge(ctx, specs, "is at most", "target", true);
}

export function IsTrue(ctx: Context, specs: Specs): [number, unknown] {
  const [lhs, ok] = specsGet(specs, ctx, "value");
  return decide("equals", lhs, ok, "true", true, false);
}

export function IsNotTrue(ctx: Context, specs: Specs): [number, unknown] {
  const [lhs, ok] = specsGet(specs, ctx, "value");
  return decide("equals", lhs, ok, "true", true, true);
}

const value = `
in:
  value: any
`;
const valueTarget = `
in:
  value: any
  target: any
`;
const valueList = `
in:
  value: any
  list: any
`;
function dictionary(x: unknown): x is Record<string, unknown> {
  return x !== null && typeof x === "object" && [null, Object.prototype].includes(Object.getPrototypeOf(x));
}

export function CountExceeds(ctx: Context, specs: Specs): [number, unknown] {
  try {
    const value = arg(ctx, specs, "value"), max = arg(ctx, specs, "max");
    if (typeof max !== "number" || !Number.isSafeInteger(max) || max < 0) throw new Error("max must be a nonnegative integer");
    const count = Array.isArray(value) ? value.length : value instanceof Map ? value.size :
      dictionary(value) ? Object.keys(value).length : undefined;
    if (count === undefined) throw new Error("value must be an array or map");
    return [count > max ? 1 : -1, { where: "value", expected: "count exceeds " + max, actual: count }];
  } catch (e) { return [-1, e]; }
}

export function HasDuplicates(ctx: Context, specs: Specs): [number, unknown] {
  try {
    const list = arg(ctx, specs, "list");
    if (!Array.isArray(list)) throw new Error("list must be a string collection");
    const seen = new Set<string>();
    let actual: string | null = null;
    for (const [i, name] of list.entries()) {
      if (typeof name !== "string") throw new Error("list[" + i + "] must be a string");
      if (seen.has(name)) actual ??= name;
      seen.add(name);
    }
    return [actual === null ? -1 : 1, { where: "list", expected: "duplicate string", actual }];
  } catch (e) { return [-1, e]; }
}

export function HasKey(ctx: Context, specs: Specs): [number, unknown] {
  try {
    const value = arg(ctx, specs, "value"), key = arg(ctx, specs, "key");
    if (typeof key !== "string") throw new Error("key must be a string");
    if (value instanceof Map ? [...value.keys()].some(k => typeof k !== "string") : !dictionary(value)) {
      throw new Error("value must be a map with string keys");
    }
    const actual = value instanceof Map ? value.has(key) : Object.hasOwn(value as object, key);
    return [actual ? 1 : -1, { where: "value", expected: "has key " + key, actual }];
  } catch (e) { return [-1, e]; }
}

export function MatchesPattern(ctx: Context, specs: Specs): [number, unknown] {
  try {
    const value = arg(ctx, specs, "value"), pattern = arg(ctx, specs, "pattern");
    if (typeof value !== "string" || typeof pattern !== "string") throw new Error("expected string value and pattern");
    return [new RegExp(pattern, "u").test(value) ? 1 : -1, value];
  } catch (e) { return [-1, e]; }
}

export async function Each(ctx: Context, specs: Specs): Promise<void> {
  const items = arg(ctx, specs, "items"), callback = arg(ctx, specs, "do");
  if (!Array.isArray(items) || typeof callback !== "function") throw new Error("Each: expected array and callback");
  for (const [index, item] of items.entries()) {
    const child = newContext();
    child.set("item", item);
    try { await callback(child, [new InSpec({ name: "item", path: ["item"] })]); }
    catch (cause) { throw new Error("Each[" + index + "]: " + cause, { cause }); }
  }
}

const rule = FuncKind.Rule;

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  Each: { fn: Each, kind: FuncKind.Do, usage: `
in:
  items: any
  do: any
` },
  CountExceeds: { fn: CountExceeds, kind: FuncKind.Rule, usage: `
in:
  value: any
  max: int64
` },
  MatchesPattern: { fn: MatchesPattern, kind: FuncKind.Rule, usage: `
in:
  value: string
  pattern: string
` },
  HasDuplicates: { fn: HasDuplicates, kind: FuncKind.Rule, usage: `
in:
  list: any
` },
  HasKey: { fn: HasKey, kind: FuncKind.Rule, usage: `
in:
  value: any
  key: string
` },
  IsEmpty: { fn: IsEmpty, kind: rule, usage: value },
  IsNotEmpty: { fn: IsNotEmpty, kind: rule, usage: value },
  Equals: { fn: Equals, kind: rule, usage: valueTarget },
  NotEquals: { fn: NotEquals, kind: rule, usage: valueTarget },
  EqualsIgnoreCase: { fn: EqualsIgnoreCase, kind: rule, usage: valueTarget },
  NotEqualsIgnoreCase: { fn: NotEqualsIgnoreCase, kind: rule, usage: valueTarget },
  IsIn: { fn: IsIn, kind: rule, usage: valueList },
  IsNotIn: { fn: IsNotIn, kind: rule, usage: valueList },
  IsGreaterThan: { fn: IsGreaterThan, kind: rule, usage: valueTarget },
  IsNotGreaterThan: { fn: IsNotGreaterThan, kind: rule, usage: valueTarget },
  IsLessThan: { fn: IsLessThan, kind: rule, usage: valueTarget },
  IsNotLessThan: { fn: IsNotLessThan, kind: rule, usage: valueTarget },
  IsAtLeast: { fn: IsAtLeast, kind: rule, usage: valueTarget },
  IsNotAtLeast: { fn: IsNotAtLeast, kind: rule, usage: valueTarget },
  IsAtMost: { fn: IsAtMost, kind: rule, usage: valueTarget },
  IsNotAtMost: { fn: IsNotAtMost, kind: rule, usage: valueTarget },
  IsTrue: { fn: IsTrue, kind: rule, usage: value },
  IsNotTrue: { fn: IsNotTrue, kind: rule, usage: value },
};
