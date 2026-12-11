import type { Spec, TraceEntry } from "toulmin";

/** Classifier abstracts content classification (LLM, ML model, keyword matching, ...). */
export interface Classifier {
  predict(text: string, category: string): number;
}

/** Action is the moderation decision. */
export type Action = "allow" | "flag" | "block";
/** verdict > 0.3 */
export const ActionAllow: Action = "allow";
/** 0 < verdict <= 0.3 */
export const ActionFlag: Action = "flag";
/** verdict <= 0 */
export const ActionBlock: Action = "block";

/**
 * Author is the content author. A class, so a ctx path may name its fields
 * either way: ["author", "verified"] or Go's ["author", "Verified"].
 */
export class Author {
  id: string;
  verified: boolean;
  postCount: number;
  trustScore: number;
  constructor(s: { id?: string; verified?: boolean; postCount?: number; trustScore?: number } = {}) {
    this.id = s.id ?? "";
    this.verified = s.verified ?? false;
    this.postCount = s.postCount ?? 0;
    this.trustScore = s.trustScore ?? 0;
  }
}

/** Channel is the channel the content is posted to (a class, like Author). */
export class Channel {
  id: string;
  type: string;
  ageGated: boolean;
  constructor(s: { id?: string; type?: string; ageGated?: boolean } = {}) {
    this.id = s.id ?? "";
    this.type = s.type ?? "";
    this.ageGated = s.ageGated ?? false;
  }
}

/** Content is the content to be moderated. */
export interface Content {
  body?: string;
  mediaURLs?: string[] | null;
  contentType?: string;
  metadata?: Record<string, unknown> | null;
}

/** ContentContext holds per-request facts for moderation evaluation. */
export interface ContentContext {
  author?: Author | null;
  channel?: Channel | null;
  metadata?: Record<string, unknown> | null;
}

/** ReviewResult holds the moderation evaluation result. */
export interface ReviewResult {
  allowed: boolean;
  verdict: number;
  action: Action;
  trace: TraceEntry[];
}

/** ClassifierSpec carries a Classifier for the content classification rules. */
export class ClassifierSpec implements Spec {
  classifier: Classifier | null;
  constructor(s: { classifier?: Classifier | null } = {}) { this.classifier = s.classifier ?? null; }
  specName(): string { return "ClassifierSpec"; }
  /** Throws when classifier is null. */
  validate(): void {
    if (this.classifier === null) throw new Error("ClassifierSpec: Classifier must not be nil");
  }
}

/** MinPostsSpec carries the minimum post count for HasMinPosts. */
export class MinPostsSpec implements Spec {
  minPosts: number;
  constructor(s: { minPosts?: number } = {}) { this.minPosts = s.minPosts ?? 0; }
  specName(): string { return "MinPostsSpec"; }
  /** Throws when minPosts is negative. */
  validate(): void {
    if (this.minPosts < 0) throw new Error(`MinPostsSpec: MinPosts must be non-negative, got ${this.minPosts}`);
  }
}

/** TrustScoreSpec carries the minimum trust score for IsTrustedUser. */
export class TrustScoreSpec implements Spec {
  minScore: number;
  constructor(s: { minScore?: number } = {}) { this.minScore = s.minScore ?? 0; }
  specName(): string { return "TrustScoreSpec"; }
  /** Throws when minScore is outside [0, 1]. */
  validate(): void {
    if (this.minScore < 0 || this.minScore > 1) {
      throw new Error(`TrustScoreSpec: MinScore must be between 0 and 1, got ${this.minScore.toFixed(6)}`);
    }
  }
}
