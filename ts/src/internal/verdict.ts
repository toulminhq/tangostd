import type { EvalResult } from "toulmin";

/** All active warrants must hold. An empty judgment fails closed. */
export function minimum(results: EvalResult[]) {
  return {
    verdict: results.reduce((v, r) => Math.min(v, r.verdict), results.length ? 1 : -1),
    trace: results.flatMap(r => r.trace ?? []),
  };
}
