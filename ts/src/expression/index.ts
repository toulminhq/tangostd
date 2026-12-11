import { FuncKind, specsGet, type Context, type Registry, type Specs } from "toulmin";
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
const rule = FuncKind.Rule;

/** Funcs lists the functions TANGO documents may call from this package. */
export const Funcs: Registry = {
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
