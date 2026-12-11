// Package-internal helpers of moderate (not re-exported from index.ts).
import { arg, newContext, specsGet, type Context, type Spec, type Specs, type TypeCheck } from "toulmin";
import { tString } from "../internal/check.js";
import { formatFloat } from "../internal/go-fmt.js";
import { goTypeName } from "../internal/policy-go-type.js";
import { ClassifierSpec, type Classifier, type Content, type ContentContext } from "./types.js";

/** tClassifier: any object with a predict method (Go: the Classifier interface). */
export const tClassifier: TypeCheck<Classifier> = {
  name: "Classifier",
  is: (v): v is Classifier =>
    typeof v === "object" && v !== null && typeof (v as { predict?: unknown }).predict === "function",
};

/** specOf returns the first element of specs that is an instance of cls (Go: specOf[T]). */
export function specOf<T extends Spec>(specs: Specs | null | undefined, cls: abstract new (...a: never[]) => T): T | null {
  for (const sp of specs ?? []) {
    if (sp instanceof cls) return sp;
  }
  return null;
}

/**
 * argNum reads the input name as a number. A number or bigint is accepted; a
 * missing input or any other type (null included) is an error, and so is NaN
 * or ±Infinity.
 */
export function argNum(ctx: Context, specs: Specs, name: string): number {
  const [v, ok] = specsGet(specs, ctx, name);
  if (!ok) throw new Error(`moderate: missing input ${JSON.stringify(name)}`);
  let n: number;
  if (typeof v === "number") n = v;
  else if (typeof v === "bigint") n = Number(v);
  else throw new Error(`moderate: input ${JSON.stringify(name)}: want a number, got ${goTypeName(v)}`);
  if (!Number.isFinite(n)) throw new Error(`moderate: input ${JSON.stringify(name)}: ${formatFloat(n)} is not a finite number`);
  return n;
}

/**
 * classify returns the classifier's score of the input body for category.
 * The classifier is the ClassifierSpec anywhere in specs; without one it is
 * the input classifier. Throws on a missing or mistyped input or a null
 * classifier.
 */
export function classify(ctx: Context, specs: Specs, category: string): number {
  const body = arg(ctx, specs, "body", tString);
  const cs = specOf(specs, ClassifierSpec);
  const c = cs ? cs.classifier : arg(ctx, specs, "classifier", tClassifier);
  if (c === null) throw new Error("moderate: classifier is nil");
  return c.predict(body, category);
}

/**
 * buildModerateContext puts a Content and ContentContext into a toulmin
 * Context: body, mediaURLs, contentType, contentMetadata, author, channel,
 * metadata. Absent fields are stored as their zero value (null, "").
 */
export function buildModerateContext(content: Content, cc: ContentContext): Context {
  const ctx = newContext();
  ctx.set("body", content.body ?? "");
  ctx.set("mediaURLs", content.mediaURLs ?? null);
  ctx.set("contentType", content.contentType ?? "");
  ctx.set("contentMetadata", content.metadata ?? null);
  ctx.set("author", cc.author ?? null);
  ctx.set("channel", cc.channel ?? null);
  ctx.set("metadata", cc.metadata ?? null);
  return ctx;
}
