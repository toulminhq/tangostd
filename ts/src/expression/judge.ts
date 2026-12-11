import { optArg, specsGet, type Context, type Fact, type Specs } from "toulmin";
import { goSprint } from "../internal/go-fmt.js";
import { compare } from "./compare.js";

/** decide turns a comparison into a verdict (1 or -1) and a Fact. */
export function decide(op: string, lhs: unknown, ok: boolean, rhs: unknown, hasRhs: boolean, negate: boolean): [number, Fact] {
  const b = compare(op, lhs, ok, rhs) !== negate;
  const expected = hasRhs ? op + " " + goSprint(rhs) : op;
  const fact: Fact = { where: "value", expected, actual: ok ? lhs : null };
  return [b ? 1 : -1, fact];
}

/** judge reads value (and rhsName when given) and decides op. */
export function judge(ctx: Context, specs: Specs, op: string, rhsName: string, negate: boolean): [number, Fact] {
  const [lhs, ok] = specsGet(specs, ctx, "value");
  let rhs: unknown = null;
  if (rhsName !== "") {
    try {
      rhs = optArg(ctx, specs, rhsName);
    } catch {
      rhs = null;
    }
  }
  return decide(op, lhs, ok, rhs, rhsName !== "", negate);
}
