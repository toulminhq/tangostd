import { arg, optArg, type Context, type Specs } from "tangine";
import { tBool, tString } from "../internal/check.js";
import { argNum, classify, specOf } from "./helpers.js";
import { MinPostsSpec, TrustScoreSpec } from "./types.js";

export function ClassificationExceeds(ctx: Context, specs: Specs): [number, unknown] {
  try {
    const category = arg(ctx, specs, "category", tString);
    const threshold = argNum(ctx, specs, "threshold");
    const score = classify(ctx, specs, category);
    if (!Number.isFinite(score)) throw new Error("moderate: invalid score for " + category);
    return [score > threshold ? 1 : -1, score];
  } catch (e) {
    return [-1, e];
  }
}

/** optFlag is the shared body of the optional-bool rules. */
function optFlag(ctx: Context, specs: Specs, name: string): [number, unknown] {
  let on: boolean | null;
  try {
    on = optArg(ctx, specs, name, tBool);
  } catch (e) {
    return [-1, e];
  }
  return on === true ? [1, null] : [-1, null];
}

/** channelIs is the shared body of the channel-type rules. */
function channelIs(ctx: Context, specs: Specs, want: string): [number, unknown] {
  let channelType: string;
  try {
    channelType = arg(ctx, specs, "channel-type", tString);
  } catch (e) {
    return [-1, e];
  }
  return channelType === want ? [1, null] : [-1, null];
}


/**
 * HasMinPosts is a rule: +1 when the input post-count is at least the
 * minimum, -1 otherwise. The minimum comes from a MinPostsSpec anywhere in
 * specs; without one it is the input min-posts. A missing or mistyped input
 * is -1 with the error as evidence. Bind post-count to the
 * author: new InSpec({ name: "post-count", path: ["author", "postCount"] }).
 */
export function HasMinPosts(ctx: Context, specs: Specs): [number, unknown] {
  let count: number;
  let minPosts: number;
  try {
    count = argNum(ctx, specs, "post-count");
    const mp = specOf(specs, MinPostsSpec);
    minPosts = mp ? mp.minPosts : argNum(ctx, specs, "min-posts");
  } catch (e) {
    return [-1, e];
  }
  return count < minPosts ? [-1, null] : [1, null];
}

/**
 * IsAdultChannel is a rule: +1 when the input age-gated is true, -1
 * otherwise. age-gated is optional (missing counts as false, evidence null);
 * a non-bool value is -1 with the error as evidence. Bind it
 * to the channel: new InSpec({ name: "age-gated", path: ["channel", "ageGated"] }).
 */
export function IsAdultChannel(ctx: Context, specs: Specs): [number, unknown] {
  return optFlag(ctx, specs, "age-gated");
}

/**
 * IsEducational is a rule: +1 when the input channel-type is "education", -1
 * otherwise. A missing or non-string channel-type is -1 with the error as
 * evidence. Bind it to the channel:
 * new InSpec({ name: "channel-type", path: ["channel", "type"] }).
 */
export function IsEducational(ctx: Context, specs: Specs): [number, unknown] {
  return channelIs(ctx, specs, "education");
}

/** IsNewsContext is IsEducational for the channel type "news". */
export function IsNewsContext(ctx: Context, specs: Specs): [number, unknown] {
  return channelIs(ctx, specs, "news");
}

/**
 * IsTrustedUser is a rule: +1 when the input trust-score is at least the
 * minimum, -1 otherwise. The minimum comes from a TrustScoreSpec anywhere in
 * specs; without one it is the input min-score. A missing or mistyped input
 * is -1 with the error as evidence. Bind trust-score to the
 * author: new InSpec({ name: "trust-score", path: ["author", "trustScore"] }).
 */
export function IsTrustedUser(ctx: Context, specs: Specs): [number, unknown] {
  let score: number;
  let minScore: number;
  try {
    score = argNum(ctx, specs, "trust-score");
    const ts = specOf(specs, TrustScoreSpec);
    minScore = ts ? ts.minScore : argNum(ctx, specs, "min-score");
  } catch (e) {
    return [-1, e];
  }
  return score < minScore ? [-1, null] : [1, null];
}

/**
 * IsVerifiedUser is a rule: +1 when the input verified is true, -1
 * otherwise. verified is optional (missing counts as false, evidence null); a
 * non-bool value is -1 with the error as evidence. Bind it to
 * the author: new InSpec({ name: "verified", path: ["author", "verified"] }).
 */
export function IsVerifiedUser(ctx: Context, specs: Specs): [number, unknown] {
  return optFlag(ctx, specs, "verified");
}
