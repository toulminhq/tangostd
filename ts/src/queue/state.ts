// Package-level queue state and types. The state object is not re-exported
// from the package entry point; tests read it the way the Go tests read the
// package variables.

/** Handler processes one message (the JSON payload bytes). Throwing fails the message. */
export type Handler = (msg: Uint8Array) => void | Promise<void>;

/** PublishConfig holds options applied to a single Publish / publishTx call. */
export interface PublishConfig {
  /** seconds */
  delay: number;
  /** "high", "normal", "low" */
  priority: string;
}

/** PublishOption configures a publishTx call (see withDelay, withPriority). */
export type PublishOption = (c: PublishConfig) => void;

/**
 * Backend is implemented by queue backends. The Publish do and publishTx
 * delegate to the installed Backend. The memory backend ships here for tests
 * and zero-config dev; a durable backend is provided outside and installed
 * with setBackend. publishTx takes tx as unknown so any driver's transaction
 * type fits; backends that cannot publish inside a transaction throw
 * ErrTxUnsupported.
 */
export interface Backend {
  publish(topic: string, data: Uint8Array, cfg: PublishConfig): Promise<void>;
  publishTx(tx: unknown, topic: string, data: Uint8Array, cfg: PublishConfig): Promise<void>;
}

/**
 * Starter is implemented by Backends that own a polling loop. start resolves
 * when signal aborts (or rejects with the loop's error).
 */
export interface Starter {
  start(signal: AbortSignal): Promise<void>;
}

export const state: {
  handlers: Map<string, Handler[]> | null;
  backend: Backend | null;
  abort: AbortController | null;
  done: Promise<void> | null;
  inited: boolean;
} = {
  handlers: null,
  backend: null,
  abort: null,
  done: null,
  inited: false,
};

/** ErrNotInitialized — Publish/publishTx called before init or setBackend. */
export const ErrNotInitialized = new Error("queue: not initialized, call Init first");
/** ErrUnknownBackend — unsupported backend name passed to init. */
export const ErrUnknownBackend = new Error("queue: unknown backend");
/** ErrTxUnsupported — the backend does not support transaction-bound publishing (memory). */
export const ErrTxUnsupported = new Error("queue: tx-bound publish not supported by current backend");

/** applyPublishOpts applies opts over the default config (priority "normal"). */
export function applyPublishOpts(opts: PublishOption[] | null): PublishConfig {
  const cfg: PublishConfig = { delay: 0, priority: "normal" };
  for (const o of opts ?? []) o(cfg);
  return cfg;
}

/**
 * dispatchMessage runs the topic's handlers in order: "done" when all succeed
 * (or the topic has none), "failed" at the first that throws.
 */
export async function dispatchMessage(hs: Map<string, Handler[]>, topic: string, payload: Uint8Array): Promise<"done" | "failed"> {
  const topicHandlers = hs.get(topic);
  if (!topicHandlers) return "done";
  for (const h of topicHandlers) {
    try {
      await h(payload);
    } catch {
      return "failed";
    }
  }
  return "done";
}

/**
 * MemoryBackend dispatches handlers synchronously — no durability, no delay,
 * no priority ordering. For tests and zero-config dev.
 */
export class MemoryBackend implements Backend {
  /** publish calls the topic's handlers in order and throws the first error. Delay and priority are ignored. */
  async publish(topic: string, data: Uint8Array, _cfg: PublishConfig): Promise<void> {
    const hs = state.handlers?.get(topic) ?? [];
    for (const h of hs) await h(data);
  }

  /** publishTx always throws ErrTxUnsupported: synchronous dispatch cannot honour a transaction. */
  async publishTx(_tx: unknown, _topic: string, _data: Uint8Array, _cfg: PublishConfig): Promise<void> {
    throw ErrTxUnsupported;
  }
}

export function newMemoryBackend(): Backend {
  return new MemoryBackend();
}
