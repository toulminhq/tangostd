import { newMemoryCache } from "../cache/model.js";

/**
 * SessionModel provides key-value + TTL storage for user-bound state (login, cart, etc.).
 *
 * set JSON-encodes value; get JSON-decodes the stored value, so a value comes
 * back as it went in. get reports found = false (and no value) when the key
 * is absent or expired. ttlMs is in milliseconds (Go: time.Duration).
 */
export interface SessionModel {
  set(key: string, value: unknown, ttlMs: number): Promise<void>;
  get(key: string): Promise<{ found: boolean; value?: unknown }>;
  delete(key: string): Promise<void>;
}

/** newMemorySession creates an in-memory SessionModel. Data is lost on restart. */
export function newMemorySession(): SessionModel {
  return newMemoryCache();
}

let defaultModel: SessionModel | null = null;

/** init sets the package-level SessionModel used by the Set, Get and Delete do functions. */
export function init(model: SessionModel | null): void {
  defaultModel = model;
}

/**
 * requireModel returns the package model set by init. Before init (or after
 * init(null)) it throws so the do functions fail instead of crashing.
 */
export function requireModel(): SessionModel {
  if (defaultModel === null) throw new Error("session: model not configured (call session.Init first)");
  return defaultModel;
}

/** Request/response shapes of the do functions (Go: DeleteRequest, GetRequest, ...). */
export interface DeleteRequest {
  key: string;
}
export type DeleteResponse = Record<string, never>;
export interface GetRequest {
  key: string;
}
export interface GetResponse {
  found: boolean;
  value: string;
}
export interface SetRequest {
  key: string;
  value: string;
  ttl: number;
}
export type SetResponse = Record<string, never>;
