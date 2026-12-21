import { FuncKind, type Registry } from "tangine";
import {
  ClassificationExceeds, HasMinPosts, IsAdultChannel, IsEducational, IsNewsContext,
  IsTrustedUser, IsVerifiedUser,
} from "./rules.js";

export {
  ClassificationExceeds, HasMinPosts, IsAdultChannel, IsEducational, IsNewsContext,
  IsTrustedUser, IsVerifiedUser,
} from "./rules.js";
export {
  Author, Channel, ClassifierSpec, MinPostsSpec, TrustScoreSpec,
  type Classifier,
} from "./types.js";

/**
 * Funcs lists the functions TANGDOWN documents may call from this package.
 * Criteria inputs (classifier, min-score, min-posts) may also arrive as the
 * typed Specs ClassifierSpec, TrustScoreSpec and MinPostsSpec.
 */
export const Funcs: Registry = {
  IsVerifiedUser: { fn: IsVerifiedUser, kind: FuncKind.Rule, usage: `
in:
  verified: bool
` },
  IsTrustedUser: { fn: IsTrustedUser, kind: FuncKind.Rule, usage: `
in:
  trust-score: float64
  min-score: float64
` },
  ClassificationExceeds: { fn: ClassificationExceeds, kind: FuncKind.Rule, usage: `
in:
  body: string
  classifier: Classifier
  category: string
  threshold: float64
` },
  IsNewsContext: { fn: IsNewsContext, kind: FuncKind.Rule, usage: `
in:
  channel-type: string
` },
  IsEducational: { fn: IsEducational, kind: FuncKind.Rule, usage: `
in:
  channel-type: string
` },
  IsAdultChannel: { fn: IsAdultChannel, kind: FuncKind.Rule, usage: `
in:
  age-gated: bool
` },
  HasMinPosts: { fn: HasMinPosts, kind: FuncKind.Rule, usage: `
in:
  post-count: int64
  min-posts: int64
` },
};
