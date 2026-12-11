import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { Graph, InSpec, newContext, registryCheck, type Context, type Specs } from "toulmin";
import {
  ActionAllow, ActionBlock, ActionFlag, Author, Channel, ClassifierSpec, ContainsHateSpeech, ContainsNSFW, ContainsSpam,
  Funcs, HasMinPosts, IsAdultChannel, IsEducational, IsNewsContext, IsTrustedUser, IsVerifiedUser, MinPostsSpec,
  TrustScoreSpec, newModerator, type Classifier,
} from "../../src/moderate/index.js";
import { argNum, buildModerateContext, classify, specOf } from "../../src/moderate/helpers.js";

// Guard / ExtractFunc (net/http middleware) are not ported, so TestGuard is skipped.

const dir = fileURLToPath(new URL("../../src/moderate", import.meta.url));
const inp = (name: string, value: unknown) => new InSpec({ name, value });
const at = (name: string, ...path: string[]) => new InSpec({ name, path });
type RuleFn = (ctx: Context, specs: Specs) => [number, unknown];

class MockClassifier implements Classifier {
  constructor(private scores: Record<string, number> = {}) {}
  predict(_text: string, category: string): number { return this.scores[category] ?? 0; }
}
const mock = (category: string, score: number) => new MockClassifier({ [category]: score });

function thrown(f: () => unknown): unknown {
  try { f(); } catch (e) { return e; }
  return undefined;
}

describe("moderate", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("argNum", () => {
    const ctx = newContext();
    const one = (v: unknown): Specs => [inp("n", v)];
    expect(argNum(ctx, one(0.25), "n")).toBe(0.25);
    expect(argNum(ctx, one(3n), "n")).toBe(3);
    expect(argNum(ctx, one(7), "n")).toBe(7);
    expect(() => argNum(ctx, one("x"), "n")).toThrow('moderate: input "n": want a number, got string');
    expect(() => argNum(ctx, one(NaN), "n")).toThrow('moderate: input "n": NaN is not a finite number');
    expect(() => argNum(ctx, one(-Infinity), "n")).toThrow('moderate: input "n": -Inf is not a finite number');
    expect(() => argNum(ctx, [], "n")).toThrow('moderate: missing input "n"');
  });

  it("classify", () => {
    const ctx = newContext();
    const mc = mock("spam", 0.9);
    const body = inp("body", "buy now");
    expect(classify(ctx, [body, new ClassifierSpec({ classifier: mc })], "spam")).toBe(0.9);
    expect(classify(ctx, [inp("classifier", mc), body], "nsfw")).toBe(0);
    expect(() => classify(ctx, [body], "spam")).toThrow();
    expect(() => classify(ctx, [body, inp("classifier", null)], "spam")).toThrow();
    expect(() => classify(ctx, [body, new ClassifierSpec()], "spam")).toThrow("moderate: classifier is nil");
    expect(() => classify(ctx, [new ClassifierSpec({ classifier: mc })], "spam")).toThrow();
  });

  it("non-finite", () => {
    const ctx = newContext();
    const [v, ev] = IsTrustedUser(ctx, [inp("trust-score", Infinity), inp("min-score", 0.5)]);
    expect(v).toBe(-1);
    expect(ev).toBeInstanceOf(Error);
    expect(IsTrustedUser(ctx, [inp("trust-score", 0.9), inp("min-score", 0.5)])[0]).toBe(1);
  });

  for (const [name, rule, category, above, limit] of [
    ["ContainsHateSpeech", ContainsHateSpeech, "hate_speech", 0.81, 0.8],
    ["ContainsNSFW", ContainsNSFW, "nsfw", 0.81, 0.8],
    ["ContainsSpam", ContainsSpam, "spam", 0.71, 0.7],
  ] as [string, RuleFn, string, number, number][]) {
    it(`${name} rule`, () => {
      const ctx = newContext();
      const body = inp("body", "text");
      expect(rule(ctx, [body, new ClassifierSpec({ classifier: mock(category, above) })])).toEqual([1, above]);
      expect(rule(ctx, [inp("classifier", mock(category, limit)), body])).toEqual([-1, limit]);
      const [v, ev] = rule(ctx, [body]);
      expect(v).toBe(-1);
      expect(ev).toBeInstanceOf(Error);
    });

    it(`${name} branches`, () => {
      const body = at("body", "body");
      let ctx = newContext();
      ctx.set("body", "test");
      expect(rule(ctx, [body])[1]).toBeInstanceOf(Error);
      ctx = newContext();
      ctx.set("body", 123);
      const [v, ev] = rule(ctx, [body, new ClassifierSpec({ classifier: mock(category, 0.95) })]);
      expect(v).toBe(-1);
      expect(ev).toBeInstanceOf(Error);
      ctx = newContext();
      ctx.set("body", "test");
      expect(rule(ctx, [body, new ClassifierSpec({ classifier: mock(category, 0.2) })])[0]).toBe(-1);
    });

    it(name, () => {
      const ctx = newContext();
      ctx.set("body", "test");
      expect(rule(ctx, [at("body", "body"), new ClassifierSpec({ classifier: mock(category, 0.95) })])[0]).toBe(1);
    });
  }

  it("HasMinPosts rule", () => {
    const ctx = newContext();
    const count = (v: unknown) => inp("post-count", v);
    const minIn = (v: unknown) => inp("min-posts", v);
    expect(HasMinPosts(ctx, [count(10), new MinPostsSpec({ minPosts: 10 })])).toEqual([1, null]);
    expect(HasMinPosts(ctx, [new MinPostsSpec({ minPosts: 10 }), count(5), minIn(1n)])).toEqual([-1, null]);
    expect(HasMinPosts(ctx, [count(100n), minIn(10n)])).toEqual([1, null]);
    expect(HasMinPosts(ctx, [count(100)])[1]).toBeInstanceOf(Error);
    expect(HasMinPosts(ctx, [count("many"), new MinPostsSpec({ minPosts: 10 })])[1]).toBeInstanceOf(Error);
  });

  it("HasMinPosts branches", () => {
    // Go's path ["author", "PostCount"] works on the Author class (field match ignores case).
    const count = at("post-count", "author", "PostCount");
    let ctx = newContext();
    ctx.set("author", new Author({ postCount: 100 }));
    expect(HasMinPosts(ctx, [count])[1]).toBeInstanceOf(Error);
    ctx = newContext();
    ctx.set("author", "not-an-author");
    const [v, ev] = HasMinPosts(ctx, [count, new MinPostsSpec({ minPosts: 10 })]);
    expect(v).toBe(-1);
    expect(ev).toBeInstanceOf(Error);
  });

  it("HasMinPosts", () => {
    for (const [c, m, want] of [[100, 10, 1], [5, 10, -1]]) {
      const ctx = newContext();
      ctx.set("author", new Author({ postCount: c }));
      expect(HasMinPosts(ctx, [at("post-count", "author", "PostCount"), new MinPostsSpec({ minPosts: m })])[0]).toBe(want);
    }
  });

  for (const [name, rule, input, obj, field] of [
    ["IsAdultChannel", IsAdultChannel, "age-gated", "channel", "AgeGated"],
    ["IsVerifiedUser", IsVerifiedUser, "verified", "author", "Verified"],
  ] as [string, RuleFn, string, string, string][]) {
    it(`${name} rule`, () => {
      const ctx = newContext();
      expect(rule(ctx, [inp(input, true)])).toEqual([1, null]);
      expect(rule(ctx, [inp(input, false)])).toEqual([-1, null]);
      expect(rule(ctx, [])).toEqual([-1, null]);
      const [v, ev] = rule(ctx, [inp(input, "yes")]);
      expect(v).toBe(-1);
      expect(ev).toBeInstanceOf(Error);
    });

    it(`${name} non-${obj}`, () => {
      const ctx = newContext();
      ctx.set(obj, `not-a-${obj}`);
      expect(rule(ctx, [at(input, obj, field)])[0]).toBe(-1);
    });

    it(name, () => {
      for (const [on, want] of [[true, 1], [false, -1]] as [boolean, number][]) {
        const ctx = newContext();
        ctx.set(obj, obj === "channel" ? new Channel({ ageGated: on }) : new Author({ verified: on }));
        expect(rule(ctx, [at(input, obj, field)])[0]).toBe(want);
      }
    });
  }

  for (const [name, rule, want] of [
    ["IsEducational", IsEducational, "education"],
    ["IsNewsContext", IsNewsContext, "news"],
  ] as [string, RuleFn, string][]) {
    it(`${name} rule`, () => {
      const ctx = newContext();
      const one = (v: unknown): Specs => [inp("channel-type", v)];
      expect(rule(ctx, one(want))).toEqual([1, null]);
      expect(rule(ctx, one("general"))).toEqual([-1, null]);
      expect(rule(ctx, [])[1]).toBeInstanceOf(Error);
      expect(rule(ctx, one(1))[1]).toBeInstanceOf(Error);
    });

    it(`${name} non-channel`, () => {
      const ctx = newContext();
      ctx.set("channel", "not-a-channel");
      expect(rule(ctx, [at("channel-type", "channel", "Type")])[0]).toBe(-1);
    });

    it(name, () => {
      for (const [t, w] of [[want, 1], ["general", -1]] as [string, number][]) {
        const ctx = newContext();
        ctx.set("channel", new Channel({ type: t }));
        expect(rule(ctx, [at("channel-type", "channel", "Type")])[0]).toBe(w);
      }
    });
  }

  it("IsTrustedUser rule", () => {
    const ctx = newContext();
    const score = (v: unknown) => inp("trust-score", v);
    const minIn = (v: unknown) => inp("min-score", v);
    expect(IsTrustedUser(ctx, [score(0.9), new TrustScoreSpec({ minScore: 0.9 })])).toEqual([1, null]);
    expect(IsTrustedUser(ctx, [new TrustScoreSpec({ minScore: 0.9 }), score(0.5), minIn(0.1)])).toEqual([-1, null]);
    expect(IsTrustedUser(ctx, [score(0.95), minIn(0.9)])).toEqual([1, null]);
    expect(IsTrustedUser(ctx, [score(0n), minIn(1n)])).toEqual([-1, null]);
    expect(IsTrustedUser(ctx, [score(0.95)])[1]).toBeInstanceOf(Error);
    expect(IsTrustedUser(ctx, [score("high"), new TrustScoreSpec({ minScore: 0.9 })])[1]).toBeInstanceOf(Error);
  });

  it("IsTrustedUser branches", () => {
    const score = at("trust-score", "author", "TrustScore");
    let ctx = newContext();
    ctx.set("author", new Author({ trustScore: 0.95 }));
    expect(IsTrustedUser(ctx, [score])[1]).toBeInstanceOf(Error);
    ctx = newContext();
    ctx.set("author", "not-an-author");
    const [v, ev] = IsTrustedUser(ctx, [score, new TrustScoreSpec({ minScore: 0.9 })]);
    expect(v).toBe(-1);
    expect(ev).toBeInstanceOf(Error);
  });

  it("IsTrustedUser", () => {
    for (const [s, m, want] of [[0.95, 0.9, 1], [0.5, 0.9, -1], [0.9, 0.9, 1]]) {
      const ctx = newContext();
      ctx.set("author", new Author({ trustScore: s }));
      expect(IsTrustedUser(ctx, [at("trust-score", "author", "TrustScore"), new TrustScoreSpec({ minScore: m })])[0]).toBe(want);
    }
  });

  it("specOf", () => {
    const ts = new TrustScoreSpec({ minScore: 0.9 });
    const specs: Specs = [inp("trust-score", 0.5), ts];
    expect(specOf(specs, TrustScoreSpec)).toBe(ts);
    expect(specOf(specs, MinPostsSpec)).toBeNull();
    expect(specOf(null, TrustScoreSpec)).toBeNull();
  });

  it("buildModerateContext", () => {
    const content = { body: "hello world", mediaURLs: ["http://example.com/a.png"], contentType: "text", metadata: { lang: "en" } };
    const cc = {
      author: new Author({ id: "u1", verified: true, postCount: 5, trustScore: 0.8 }),
      channel: new Channel({ id: "c1", type: "public", ageGated: false }),
      metadata: { source: "web" },
    };
    const ctx = buildModerateContext(content, cc);
    expect(ctx.get("body")).toBe(content.body);
    expect(ctx.get("mediaURLs")).toBe(content.mediaURLs);
    expect(ctx.get("contentType")).toBe(content.contentType);
    expect(ctx.get("contentMetadata")).toBe(content.metadata);
    expect(ctx.get("author")).toBe(cc.author);
    expect(ctx.get("channel")).toBe(cc.channel);
    expect(ctx.get("metadata")).toBe(cc.metadata);
  });

  it("SpecName and Validate", () => {
    expect(new ClassifierSpec({ classifier: new MockClassifier() }).specName()).toBe("ClassifierSpec");
    expect(() => new ClassifierSpec({ classifier: null }).validate()).toThrow("ClassifierSpec: Classifier must not be nil");
    expect(() => new ClassifierSpec({ classifier: new MockClassifier() }).validate()).not.toThrow();
    expect(new MinPostsSpec({ minPosts: 10 }).specName()).toBe("MinPostsSpec");
    expect(() => new MinPostsSpec({ minPosts: -1 }).validate()).toThrow("MinPostsSpec: MinPosts must be non-negative, got -1");
    expect(() => new MinPostsSpec({ minPosts: 5 }).validate()).not.toThrow();
    expect(new TrustScoreSpec({ minScore: 0.9 }).specName()).toBe("TrustScoreSpec");
    expect(() => new TrustScoreSpec({ minScore: -0.1 }).validate())
      .toThrow("TrustScoreSpec: MinScore must be between 0 and 1, got -0.100000");
    expect(() => new TrustScoreSpec({ minScore: 1.1 }).validate()).toThrow();
    expect(() => new TrustScoreSpec({ minScore: 0.5 }).validate()).not.toThrow();
  });

  const verifiedSpec = at("verified", "author", "Verified");
  const verifiedAuthor = () => ({ author: new Author({ verified: true }), channel: new Channel({ type: "general" }) });

  it("Review allow", () => {
    const g = new Graph("test:allow");
    g.rule(IsVerifiedUser).with(verifiedSpec);
    expect(newModerator(g).review({ body: "hello" }, verifiedAuthor()).action).toBe(ActionAllow);
  });

  it("Review block", () => {
    const g = new Graph("test:block");
    const verified = g.rule(IsVerifiedUser).with(verifiedSpec);
    const hate = g.counter(ContainsHateSpeech).with(at("body", "body"))
      .with(new ClassifierSpec({ classifier: mock("hate_speech", 0.95) }));
    hate.attacks(verified);
    expect(newModerator(g).review({ body: "hate content" }, verifiedAuthor()).action).toBe(ActionBlock);
  });

  it("Review branches", () => {
    const cycleA: RuleFn = () => [1, null];
    const cycleB: RuleFn = () => [1, null];
    let g = new Graph("test:cycle");
    const a = g.rule(cycleA);
    const b = g.counter(cycleB);
    b.attacks(a);
    a.attacks(b);
    const cc = { author: new Author(), channel: new Channel() };
    expect(thrown(() => newModerator(g).review({ body: "hello" }, cc))).toBeInstanceOf(Error);

    const empty = newModerator(new Graph("test:empty")).review({ body: "hello" }, cc);
    expect(empty).toEqual({ allowed: false, verdict: -1, action: ActionBlock, trace: [] });

    g = new Graph("test:flag");
    g.rule(IsVerifiedUser).with(verifiedSpec).qualifier(0.6);
    const flag = newModerator(g).review({ body: "hello" }, verifiedAuthor());
    expect(flag.action).toBe(ActionFlag);
    expect(flag.allowed).toBe(false);
  });

  it("Review news defeat", () => {
    const g = new Graph("test:news-defeat");
    const verified = g.rule(IsVerifiedUser).with(verifiedSpec);
    const hate = g.counter(ContainsHateSpeech).with(at("body", "body"))
      .with(new ClassifierSpec({ classifier: mock("hate_speech", 0.95) }));
    const news = g.except(IsNewsContext).with(at("channel-type", "channel", "Type"));
    hate.attacks(verified);
    news.attacks(hate);
    const r = newModerator(g).review({ body: "news quote with hate speech" },
      { author: new Author({ verified: true }), channel: new Channel({ type: "news" }) });
    expect(r.action).not.toBe(ActionBlock);
  });

  it("Review spam trusted defeat", () => {
    const g = new Graph("test:trusted-defeat");
    const verified = g.rule(IsVerifiedUser).with(verifiedSpec);
    const spam = g.counter(ContainsSpam).with(at("body", "body")).with(new ClassifierSpec({ classifier: mock("spam", 0.9) }));
    const trusted = g.except(IsTrustedUser).with(at("trust-score", "author", "TrustScore"))
      .with(new TrustScoreSpec({ minScore: 0.9 }));
    spam.attacks(verified);
    trusted.attacks(spam);
    const r = newModerator(g).review({ body: "looks like spam" },
      { author: new Author({ verified: true, trustScore: 0.95 }), channel: new Channel() });
    expect(r.action).not.toBe(ActionBlock);
  });

  it("Review trace included", () => {
    const g = new Graph("test:trace");
    g.rule(IsVerifiedUser).with(verifiedSpec);
    const r = newModerator(g).review({ body: "hello" }, { author: new Author({ verified: true }), channel: new Channel() });
    expect(r.trace.length).toBeGreaterThan(0);
  });
});
