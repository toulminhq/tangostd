import { FuncKind, type Registry } from "toulmin";
import {
  ContainsHateSpeech, ContainsNSFW, ContainsSpam, HasMinPosts, IsAdultChannel, IsEducational, IsNewsContext,
  IsTrustedUser, IsVerifiedUser,
} from "./rules.js";

export {
  ContainsHateSpeech, ContainsNSFW, ContainsSpam, HasMinPosts, IsAdultChannel, IsEducational, IsNewsContext,
  IsTrustedUser, IsVerifiedUser,
} from "./rules.js";
export {
  ActionAllow, ActionBlock, ActionFlag, Author, Channel, ClassifierSpec, MinPostsSpec, TrustScoreSpec,
  type Action, type Classifier, type Content, type ContentContext, type ReviewResult,
} from "./types.js";
export { Moderator, newModerator } from "./moderator.js";

/**
 * Funcs lists the functions TANGO documents may call from this package.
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
  ContainsHateSpeech: { fn: ContainsHateSpeech, kind: FuncKind.Rule, usage: `
in:
  body: string
  classifier: Classifier
` },
  ContainsSpam: { fn: ContainsSpam, kind: FuncKind.Rule, usage: `
in:
  body: string
  classifier: Classifier
` },
  ContainsNSFW: { fn: ContainsNSFW, kind: FuncKind.Rule, usage: `
in:
  body: string
  classifier: Classifier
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
