import { arg, FuncKind, type Context, type Registry, type Specs } from "tangine";
import { tInt64, tString } from "../internal/check.js";

/**
 * ServiceError is the canonical service-layer error. Status is the HTTP
 * status, Code a machine-readable code, Message a neutral message, Details
 * optional structured details, Cause the server-side cause (never sent to the
 * client). `message` (Error.message) equals Message, like Go's Error().
 */
export class ServiceError extends Error {
  status: number;
  code: string;
  details: Record<string, unknown> | null;
  override cause: unknown;

  constructor(status = 0, code = "", message = "", cause: unknown = null) {
    super(message);
    this.name = "ServiceError";
    this.status = status;
    this.code = code;
    this.details = null;
    this.cause = cause;
  }

  /** Unwrap exposes Cause, like Go's errors.Unwrap. */
  unwrap(): unknown {
    return this.cause;
  }
}

/** newError constructs a ServiceError with no cause (Go: New). */
export function newError(status: number, code: string, message: string): ServiceError {
  return new ServiceError(status, code, message);
}

/** wrap constructs a ServiceError that keeps the underlying cause (Go: Wrap). */
export function wrap(status: number, code: string, message: string, cause: unknown): ServiceError {
  return new ServiceError(status, code, message, cause);
}

/** withDetails attaches details and returns the same error; null stays null. */
export function withDetails(err: ServiceError | null, details: Record<string, unknown>): ServiceError | null {
  if (err === null) return null;
  err.details = details;
  return err;
}

/**
 * Response is the TANGDOWN refusal do. It always throws: a ServiceError with
 * status = code and message = message. A missing or mistyped input throws a
 * plain Error instead.
 */
export function Response(ctx: Context, specs: Specs): void {
  const code = arg(ctx, specs, "code", tInt64);
  const message = arg(ctx, specs, "message", tString);
  throw newError(code, "", message);
}

/** Funcs lists the functions TANGDOWN documents may call from this package. */
export const Funcs: Registry = {
  Response: { fn: Response, kind: FuncKind.Do, usage: `
in:
  code: int64
  message: string
` },
};
