let injected: typeof fetch | null = null;

/**
 * init (Go Init) sets the fetch function FetchTokeninfo sends requests with.
 * null (the default) means the global fetch. Tests inject a fetch that
 * answers in process, so no network is used.
 */
export function init(f: typeof fetch | null): void {
  injected = f;
}

/** currentFetch (Go currentClient) returns the injected fetch, or the global fetch. */
export function currentFetch(): typeof fetch {
  return injected ?? globalThis.fetch;
}
