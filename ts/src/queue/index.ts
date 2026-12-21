import { arg, FuncKind, optArg, type Context, type Registry, type Specs } from "tangine";
import { tInt64, tString } from "../internal/check.js";
import { marshalJSON } from "../internal/cache-json.js";
import {
  applyPublishOpts,
  ErrNotInitialized,
  newMemoryBackend,
  state,
  type Backend,
  type Handler,
  type PublishOption,
  type Starter,
} from "./state.js";

export {
  ErrNotInitialized,
  ErrUnknownBackend,
  ErrTxUnsupported,
  type Backend,
  type Handler,
  type PublishConfig,
  type PublishOption,
  type Starter,
} from "./state.js";

/**
 * init initializes the queue with the memory backend. Only "memory" is
 * accepted; for durable backends call setBackend with an external Backend.
 */
export function init(backendName: string): void {
  if (backendName !== "memory") {
    throw new Error('queue: Init only accepts "memory"; use SetBackend for durable backends');
  }
  state.backend = newMemoryBackend();
  state.handlers = new Map();
  state.inited = true;
}

/**
 * setBackend installs an externally constructed Backend (e.g. a postgres
 * implementation). Handlers registered with subscribe survive the swap.
 */
export function setBackend(b: Backend): void {
  state.backend = b;
  if (state.handlers === null) state.handlers = new Map();
  state.inited = true;
}

/**
 * subscribe registers a handler for topic. Handlers of one topic run in
 * registration order. Call it after init or setBackend (before, it throws;
 * Go panics on the nil handler map).
 */
export function subscribe(topic: string, handler: Handler): void {
  if (state.handlers === null) throw new Error("queue: Subscribe called before Init or SetBackend");
  const hs = state.handlers.get(topic) ?? [];
  hs.push(handler);
  state.handlers.set(topic, hs);
}

function isStarter(b: unknown): b is Starter {
  return typeof (b as Starter | null)?.start === "function";
}

function aborted(signal: AbortSignal): Promise<void> {
  return new Promise((resolve) => {
    if (signal.aborted) resolve();
    else signal.addEventListener("abort", () => resolve(), { once: true });
  });
}

/**
 * start begins processing queued messages. It resolves when signal aborts
 * (or close is called). For backends that do not implement Starter it only
 * waits for the abort (memory semantics); a Starter's error rejects it.
 */
export function start(signal?: AbortSignal): Promise<void> {
  const b = state.backend;
  const ac = new AbortController();
  if (signal) {
    if (signal.aborted) ac.abort();
    else signal.addEventListener("abort", () => ac.abort(), { once: true });
  }
  state.abort = ac;
  const run = (async () => {
    if (isStarter(b)) return b.start(ac.signal);
    await aborted(ac.signal);
  })();
  state.done = run.then(
    () => undefined,
    () => undefined,
  );
  return run;
}

/** close stops the polling loop (if any), waits for start to finish, and resets package state. */
export async function close(): Promise<void> {
  const ac = state.abort;
  const d = state.done;
  ac?.abort();
  if (d) await d;
  state.inited = false;
  state.handlers = null;
  state.backend = null;
  state.abort = null;
  state.done = null;
}

/** withDelay sets the delivery delay in seconds. */
export function withDelay(seconds: number): PublishOption {
  return (c) => {
    c.delay = seconds;
  };
}

/** withPriority sets the message priority ("high", "normal", "low"). */
export function withPriority(p: string): PublishOption {
  return (c) => {
    c.priority = p;
  };
}

function encode(payload: unknown): Uint8Array {
  return Buffer.from(marshalJSON(payload), "utf8");
}

/**
 * publishTx enqueues payload on topic inside the caller's transaction. tx is
 * driver-neutral; the active Backend checks the type it expects. The memory
 * backend throws ErrTxUnsupported. The caller commits or rolls back.
 */
export async function publishTx(tx: unknown, topic: string, payload: unknown, ...opts: PublishOption[]): Promise<void> {
  if (!state.inited || state.backend === null) throw ErrNotInitialized;
  const b = state.backend;
  const cfg = applyPublishOpts(opts);
  const data = encode(payload);
  await b.publishTx(tx, topic, data, cfg);
}

const txKey = Symbol("queue.tx");

/** TxContext wraps a tangine Context and carries a transaction for Publish. */
class TxContext implements Context {
  readonly [txKey]: unknown;
  constructor(
    private readonly base: Context,
    tx: unknown,
  ) {
    this[txKey] = tx;
  }
  get(key: string): unknown {
    return this.base.get(key);
  }
  set(key: string, value: unknown): void {
    this.base.set(key, value);
  }
}

/**
 * withTx returns a Context that reads and writes through ctx and carries tx,
 * the caller's open transaction. Publish called with it enqueues through
 * Backend.publishTx inside tx (outbox: a rollback also cancels the message).
 * A null or undefined tx means no transaction. ctx itself is unchanged.
 */
export function withTx(ctx: Context, tx: unknown): Context {
  return new TxContext(ctx, tx);
}

function txOf(ctx: Context): unknown {
  return ctx instanceof TxContext ? ctx[txKey] : undefined;
}

/**
 * Publish serializes payload to JSON and hands it to the active Backend with
 * the delivery options. When ctx carries a transaction (see withTx) it uses
 * Backend.publishTx (memory throws ErrTxUnsupported and dispatches nothing);
 * otherwise Backend.publish.
 *
 * Inputs: topic (string, required); payload (any, required, not null);
 * delay (int64 seconds, optional; memory ignores it); priority (string,
 * optional, "high" / "normal" (default) / "low"; memory ignores it).
 *
 * Throws ErrNotInitialized before init or setBackend; a missing or mistyped
 * input; a JSON marshal failure; the backend's error (for memory, the first
 * failing handler's error). A topic without subscribers is not an error.
 */
export async function Publish(ctx: Context, specs: Specs): Promise<void> {
  if (!state.inited || state.backend === null) throw ErrNotInitialized;
  const b = state.backend;
  const topic = arg(ctx, specs, "topic", tString);
  const payload = arg(ctx, specs, "payload");
  const delay = optArg(ctx, specs, "delay", tInt64) ?? 0;
  const priority = optArg(ctx, specs, "priority", tString) ?? "";
  const opts: PublishOption[] = [withDelay(delay)];
  if (priority !== "") opts.push(withPriority(priority));
  const data = encode(payload);
  const tx = txOf(ctx);
  if (tx !== null && tx !== undefined) {
    await b.publishTx(tx, topic, data, applyPublishOpts(opts));
    return;
  }
  await b.publish(topic, data, applyPublishOpts(opts));
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  Publish: {
    fn: Publish,
    kind: FuncKind.Do,
    usage: `
in:
  topic: string
  payload: any
  delay: int64
  priority: string
`,
  },
};
