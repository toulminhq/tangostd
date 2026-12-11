import { wrap } from "../errors/index.js";

/** causes walks err and its `cause` chain (Go: errors.Is / errors.As unwrapping). */
function* causes(err: unknown): Generator<unknown> {
  const seen = new Set<unknown>();
  let e: unknown = err;
  while (e !== null && e !== undefined && !seen.has(e)) {
    seen.add(e);
    yield e;
    e = typeof e === "object" ? (e as { cause?: unknown }).cause : undefined;
  }
}

/**
 * isNotFound reports whether err is a backend "not found": an ENOENT
 * (local), an S3 error named or coded NoSuchKey, or an S3 error whose HTTP
 * status is 404. The `cause` chain is searched too.
 */
export function isNotFound(err: unknown): boolean {
  for (const e of causes(err)) {
    if (typeof e !== "object" || e === null) continue;
    const o = e as { code?: unknown; name?: unknown; Code?: unknown; $metadata?: { httpStatusCode?: unknown } };
    if (o.code === "ENOENT" || o.name === "NoSuchKey" || o.Code === "NoSuchKey") return true;
    if (o.$metadata?.httpStatusCode === 404) return true;
  }
  return false;
}

/**
 * wrapNotFound wraps err as wrap(404, "not_found", "file not found", err)
 * when the backend reports a missing file (see isNotFound). Any other error
 * is returned unchanged.
 */
export function wrapNotFound(err: unknown): unknown {
  if (isNotFound(err)) return wrap(404, "not_found", "file not found", err);
  return err;
}
