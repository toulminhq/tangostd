import { describe, it, expect } from "vitest";
import { fileURLToPath } from "node:url";
import { newContext, registryCheck, InSpec, type Specs } from "tangine";
import {
  close,
  ErrNotInitialized,
  ErrTxUnsupported,
  Funcs,
  init,
  Publish,
  publishTx,
  setBackend,
  start,
  subscribe,
  withDelay,
  withPriority,
  withTx,
  type Backend,
  type PublishConfig,
  type Starter,
} from "../../src/queue/index.js";
import { applyPublishOpts, dispatchMessage, MemoryBackend, newMemoryBackend, state, type Handler } from "../../src/queue/state.js";

const dir = fileURLToPath(new URL("../../src/queue", import.meta.url));
const text = (b: Uint8Array | null) => (b === null ? "" : Buffer.from(b).toString("utf8"));
const bytes = (s: string) => Buffer.from(s, "utf8");
const inp = (name: string, v: unknown) => new InSpec({ name, value: v });

/** fakeBackend records the last publish and can fail on demand. Its start resolves `started` and waits for the abort. */
class FakeBackend implements Backend, Starter {
  topic = "";
  data = "";
  tx: unknown = undefined;
  cfg: PublishConfig | null = null;
  err: Error | null = null;
  started: Promise<void>;
  private markStarted!: () => void;
  constructor() {
    this.started = new Promise((r) => (this.markStarted = r));
  }
  async publish(topic: string, data: Uint8Array, cfg: PublishConfig): Promise<void> {
    this.topic = topic;
    this.data = text(data);
    this.cfg = cfg;
    if (this.err) throw this.err;
  }
  async publishTx(tx: unknown, topic: string, data: Uint8Array, cfg: PublishConfig): Promise<void> {
    this.tx = tx;
    await this.publish(topic, data, cfg);
  }
  async start(signal: AbortSignal): Promise<void> {
    this.markStarted();
    await new Promise<void>((r) => (signal.aborted ? r() : signal.addEventListener("abort", () => r(), { once: true })));
    if (this.err) throw this.err;
  }
}

/** A backend without start (not a Starter), for the publish-only tests. */
class PlainFake implements Backend {
  inner = new FakeBackend();
  publish(t: string, d: Uint8Array, c: PublishConfig) {
    return this.inner.publish(t, d, c);
  }
  publishTx(tx: unknown, t: string, d: Uint8Array, c: PublishConfig) {
    return this.inner.publishTx(tx, t, d, c);
  }
}

describe("queue", () => {
  it("Funcs", () => {
    expect(() => registryCheck(Funcs, dir)).not.toThrow();
  });

  it("applyPublishOpts", () => {
    expect(applyPublishOpts(null)).toEqual({ delay: 0, priority: "normal" });
    expect(applyPublishOpts([withDelay(10), withPriority("high"), withPriority("low")])).toEqual({ delay: 10, priority: "low" });
  });

  it("withDelay / withPriority", () => {
    const a: PublishConfig = { delay: 0, priority: "high" };
    withDelay(30)(a);
    expect(a).toEqual({ delay: 30, priority: "high" });
    const b: PublishConfig = { delay: 5, priority: "" };
    withPriority("high")(b);
    expect(b).toEqual({ delay: 5, priority: "high" });
  });

  it("close", async () => {
    await close();
    const fb = new FakeBackend();
    setBackend(fb);
    let settled = false;
    let startErr: unknown = null;
    const p = start().then(
      () => (settled = true),
      (e) => {
        settled = true;
        startErr = e;
      },
    );
    await fb.started;
    await close();
    expect(settled, "close returned before start").toBe(true);
    expect(startErr).toBeNull();
    await p;
    expect(state).toEqual({ inited: false, handlers: null, backend: null, abort: null, done: null });
  });

  it("dispatchMessage", async () => {
    let got = "";
    const hs = new Map<string, Handler[]>([
      ["ok", [(msg) => void (got = text(msg))]],
      [
        "fail",
        [
          () => {
            throw new Error("boom");
          },
        ],
      ],
    ]);
    expect(await dispatchMessage(hs, "none", new Uint8Array())).toBe("done");
    expect(await dispatchMessage(hs, "ok", bytes("m"))).toBe("done");
    expect(got).toBe("m");
    expect(await dispatchMessage(hs, "fail", new Uint8Array())).toBe("failed");
  });

  it("init", async () => {
    await close();
    expect(() => init("postgres")).toThrow('queue: Init only accepts "memory"; use SetBackend for durable backends');
    expect(state.inited).toBe(false);
    init("memory");
    expect(state.inited).toBe(true);
    expect(state.handlers).not.toBeNull();
    expect(state.backend).not.toBeNull();
    await close();
  });

  it("memory backend publish", async () => {
    await close();
    init("memory");
    const m = new MemoryBackend();
    await expect(m.publish("none", new Uint8Array(), { delay: 0, priority: "" })).resolves.toBeUndefined();
    const calls: string[] = [];
    const boom = new Error("boom");
    subscribe("t", (msg) => void calls.push("1:" + text(msg)));
    subscribe("t", () => {
      calls.push("2");
      throw boom;
    });
    subscribe("t", () => void calls.push("3"));
    await expect(m.publish("t", bytes("m"), { delay: 30, priority: "high" })).rejects.toBe(boom);
    expect(calls).toEqual(["1:m", "2"]);
    await close();
  });

  it("memory backend publishTx", async () => {
    await expect(new MemoryBackend().publishTx(null, "t", new Uint8Array(), { delay: 0, priority: "" })).rejects.toBe(ErrTxUnsupported);
  });

  it("newMemoryBackend", () => {
    expect(newMemoryBackend()).toBeInstanceOf(MemoryBackend);
  });

  it("Publish", async () => {
    const ctx = newContext();
    await close();
    await expect(Publish(ctx, [inp("topic", "t"), inp("payload", "data")])).rejects.toBe(ErrNotInitialized);
    init("memory");
    const results: Record<string, string> = {};
    subscribe("topic.a", (msg) => void (results["a"] = text(msg)));
    subscribe("topic.b", (msg) => void (results["b"] = text(msg)));
    await Publish(ctx, [inp("topic", "topic.a"), inp("payload", { hello: "world" })]);
    await Publish(ctx, [inp("topic", "topic.b"), inp("payload", "beta"), inp("delay", 30), inp("priority", "high")]);
    expect(results).toEqual({ a: `{"hello":"world"}`, b: `"beta"` });
    await Publish(ctx, [inp("topic", "no.subscriber"), inp("payload", "x")]);
    const boom = new Error("boom");
    subscribe("fail", () => {
      throw boom;
    });
    await expect(Publish(ctx, [inp("topic", "fail"), inp("payload", 1)])).rejects.toBe(boom);
    const bad: Record<string, Specs> = {
      "missing topic": [inp("payload", "x")],
      "missing payload": [inp("topic", "t")],
      "bad delay": [inp("topic", "t"), inp("payload", "x"), inp("delay", "30")],
      "bad priority": [inp("topic", "t"), inp("payload", "x"), inp("priority", 1)],
      marshal: [inp("topic", "t"), inp("payload", () => 1)],
    };
    for (const [name, specs] of Object.entries(bad)) await expect(Publish(ctx, specs), name).rejects.toThrow();
    const fb = new PlainFake();
    setBackend(fb);
    await Publish(ctx, [inp("topic", "t"), inp("payload", "x"), inp("delay", 30), inp("priority", "low")]);
    expect([fb.inner.topic, fb.inner.data, fb.inner.cfg]).toEqual(["t", `"x"`, { delay: 30, priority: "low" }]);
    await Publish(ctx, [inp("topic", "t"), inp("payload", 1)]);
    expect([fb.inner.data, fb.inner.cfg]).toEqual(["1", { delay: 0, priority: "normal" }]);
    await expect(Publish(ctx, [inp("topic", "t"), inp("payload", null)])).rejects.toThrow();
    await close();
  });

  it("publishTx", async () => {
    await close();
    await expect(publishTx(null, "t", { k: "v" })).rejects.toBe(ErrNotInitialized);
    init("memory");
    await expect(publishTx(null, "t", { k: "v" })).rejects.toBe(ErrTxUnsupported);
    await expect(publishTx(null, "t", () => 1)).rejects.toThrow();
    const fb = new PlainFake();
    setBackend(fb);
    await publishTx("tx1", "order.created", 7, withDelay(5), withPriority("high"));
    expect([fb.inner.tx, fb.inner.topic, fb.inner.data, fb.inner.cfg]).toEqual(["tx1", "order.created", "7", { delay: 5, priority: "high" }]);
    await close();
  });

  it("Publish with tx", async () => {
    const specs = [inp("topic", "order.created"), inp("payload", 7), inp("delay", 5), inp("priority", "high")];
    const txCtx = withTx(newContext(), "tx1");
    await close();
    // memory: a transaction-bound publish is unsupported and dispatches nothing.
    init("memory");
    let delivered = 0;
    subscribe("order.created", () => void delivered++);
    await expect(Publish(txCtx, specs)).rejects.toBe(ErrTxUnsupported);
    expect(delivered).toBe(0);
    const noTx = withTx(newContext(), null);
    await Publish(noTx, specs);
    expect(delivered).toBe(1);
    // durable stand-in: the tx reaches publishTx with the options; without a tx, publish gets no tx.
    const fb = new PlainFake();
    setBackend(fb);
    await Publish(txCtx, specs);
    expect([fb.inner.tx, fb.inner.topic, fb.inner.data, fb.inner.cfg]).toEqual(["tx1", "order.created", "7", { delay: 5, priority: "high" }]);
    const fb2 = new PlainFake();
    setBackend(fb2);
    await Publish(newContext(), specs);
    expect([fb2.inner.tx, fb2.inner.data]).toEqual([undefined, "7"]);
    fb2.inner.err = new Error("tx down");
    await expect(Publish(txCtx, specs)).rejects.toBe(fb2.inner.err);
    expect(fb2.inner.tx).toBe("tx1");
    await close();
  });

  it("setBackend", async () => {
    await close();
    const fb = new PlainFake();
    setBackend(fb);
    expect(state.inited).toBe(true);
    expect(state.backend).toBe(fb);
    expect(state.handlers).not.toBeNull();
    subscribe("t", () => {});
    setBackend(new PlainFake());
    expect(state.handlers?.get("t")?.length).toBe(1);
    await close();
  });

  it("start", async () => {
    await close();
    init("memory");
    const ac = new AbortController();
    ac.abort();
    await expect(start(ac.signal)).resolves.toBeUndefined();
    const boom = new Error("boom");
    const fb = new FakeBackend();
    fb.err = boom;
    setBackend(fb);
    const ac2 = new AbortController();
    const p = start(ac2.signal);
    await fb.started;
    ac2.abort();
    await expect(p).rejects.toBe(boom);
    await close();
  });

  it("subscribe", async () => {
    await close();
    expect(() => subscribe("t", () => {})).toThrow();
    init("memory");
    const order: number[] = [];
    subscribe("t", () => void order.push(1));
    subscribe("t", () => void order.push(2));
    const hs = state.handlers?.get("t") ?? [];
    expect(hs.length).toBe(2);
    for (const h of hs) await h(new Uint8Array());
    expect(order).toEqual([1, 2]);
    await close();
  });

  it("withTx", async () => {
    // Go reads the tx back with ctx.Value(txKey{}); here it is observed through Publish.
    const base = newContext();
    base.set("k", "v");
    const ctx = withTx(base, "tx1");
    expect(ctx.get("k")).toBe("v");
    ctx.set("w", 1);
    expect(base.get("w")).toBe(1);
    await close();
    const fb = new PlainFake();
    setBackend(fb);
    const specs = [inp("topic", "t"), inp("payload", 1)];
    await Publish(ctx, specs);
    expect(fb.inner.tx).toBe("tx1");
    fb.inner.tx = undefined;
    await Publish(base, specs);
    expect(fb.inner.tx, "base context changed").toBeUndefined();
    await Publish(withTx(ctx, null), specs);
    expect(fb.inner.tx, "null tx must clear the transaction").toBeUndefined();
    await close();
  });
});
