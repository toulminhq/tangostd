/**
 * isNotFound reports whether err is an S3 error named or coded NoSuchKey
 * (DeleteObject has no modeled errors) or an S3 error whose HTTP status is 404.
 */
export function isNotFound(err: unknown): boolean {
  if (typeof err !== "object" || err === null) return false;
  const o = err as { name?: unknown; Code?: unknown; $metadata?: { httpStatusCode?: unknown } };
  return o.name === "NoSuchKey" || o.Code === "NoSuchKey" || o.$metadata?.httpStatusCode === 404;
}
